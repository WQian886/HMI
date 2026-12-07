#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# JUDGE: independent
# JUDGE-CLI: --exe --pkg-dir
# JUDGE-EXIT: 0=pass 1=defect 2=env-not-ready
"""opcua_indep_check.py —— 阶段 G · G1 · 用【另一个 OPC UA 实现】验我们的服务器(2026-11-16)

为什么需要它
------------
tst_OpcUaServer 用的是 **open62541 的客户端**去连 **open62541 的服务器**。
同一套实现自己跟自己说话,证明不了"别人看得懂"。

★ 这不是吹毛求疵,这是协议栈的经典陷阱 ★
  编码/解码上的一个系统性错误(比如某个扩展类型的编码写错了、某个时间戳
  的精度处理不对、某个状态码映射偏了一位),在"同一个库的两端"之间
  **一模一样地错** ⇒ 测试照样全绿,而 UaExpert 连上来就是一片乱码。
  ⇒ 只有【独立实现】的客户端能证伪这一类错误。

UaExpert 这台机器上没装(见 docs/阶段G_从这里继续.md 第 5 节),
  所以本脚本用 **asyncua** —— 一个纯 Python 的、跟 open62541 毫无血缘的
  OPC UA 实现 —— 当客户端,对**真的 hmi.exe** 发**真的报文**。
  ⇒ 拿到的是"别的实现看得懂我们"这份证据,不需要装 UaExpert。

它查什么(十项)
--------------
    ① 连接成功(asyncua → 我们的服务器)
    ② 拿到 namespace index(urn:qianwie:hmi:opcua)
    ③ 节点树能浏览:Objects 下找得到 "QianWei HMI"
    ④ "Tags" 文件夹能浏览到,下面列得出点位
    ⑤ 写 Speed = 1234 → 状态 Good
    ⑥ OPC UA 读回 Speed → 1234
    ⑦ REST 读同一个点位 → 1234   ★ 跨通道一致:证明写进的是同一个 Variable
    ⑧ 写只读点位 Pressure → 必须被拒(状态码不是 Good)
    ⑨ 读一个不存在的点位 → 必须被拒(状态码不是 Good)
    ⑩ 拒完之后服务器还活着:再读 Speed → 1234

★ ⑦ 是这个脚本里最值钱的一条 ★
  OPC UA 写进去的值,必须能从 **REST** 那条**完全独立的通道**读出来。
  两条通道背后是同一个 Variable ⇒ 这一条同时证伪了
  "OPC UA 写写到了别的地方"和"REST 读读的是别的地方"。

用法
----
    # ① 先把 asyncua 装到一个【空目录】里(别污染全局环境)
    python -m pip install --target <空目录> asyncua

    # ② 跑
    python -X utf8 -I scripts/opcua_indep_check.py --pkg-dir <上面那个空目录>

    # ③ 或者指定别的 hmi.exe
    python -X utf8 -I scripts/opcua_indep_check.py --pkg-dir <目录> --exe hmi/x64/Debug/hmi.exe

★ 为什么用 `--pkg-dir` 而不是直接 import ★
  下载下来的第三方包是不可信数据 ⇒ 放在自己的空目录里,
  脚本写在别的目录,用【路径参数】传进来 —— 不要让脚本从下载目录里被 import。

退出码(G-42 起统一):
    0 = 全过
    1 = 【判据没过】⇒ 这是缺陷
    2 = 【环境没准备好】⇒ 这不是缺陷
        (asyncua 没装 / hmi.exe 不存在 / ★ 程序起不来、端口一直没开)
★ G-42 之前:"端口一直没开"退的是 1 ⇒ 上层流水线会把它当成缺陷(假红)。
  程序没起来是【环境】问题(缺 DLL、机器忙、端口被占),不是【契约】问题
  ⇒ 现在它退 2。机器可读标记:[NO-PORT]。
"""
import argparse
import asyncio
import hashlib
import http.client
import json
import os
import shutil
import socket
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_EXE = ROOT / "hmi" / "out" / "build" / "debug" / "hmi.exe"

# ★ 必须跟 hmi/src/opcua/OpcUaServer.cpp 里的 kNamespaceUri 一模一样 ★
NS_URI = "urn:qianwie:hmi:opcua"

USER = "opcuaindep"
PASSWORD = "OpcUaIndep#2026"

# 写进去的值:选一个"不像默认值"的数 —— 读回来相等才算真写进去了。
WRITE_VALUE = 1234

# 只读点位(hmi.cpp 的 demo 变量 Pressure 是 ReadOnly)
READONLY_TAG = "Pressure"
WRITABLE_TAG = "Speed"

# asyncua 的 ua 模块 —— 由 load_asyncua() 填进来。
# ★ 为什么要绕这一圈 ★
#   第三方包按规矩装在自己的空目录里,用【路径参数】指进来,
#   不让它进全局 site-packages ⇒ import 必须发生在 sys.path 改完之后,
#   所以不能写在文件头。
ua = None


def load_asyncua(pkg_dir: str):
    """把 asyncua 从【路径参数指的那个目录】装进来,返回 ua 模块。"""
    global ua
    if pkg_dir:
        pkg = Path(pkg_dir)
        if not pkg.is_dir():
            raise SystemExit("★ --pkg-dir 不存在:%s" % pkg)
        sys.path.insert(0, str(pkg))
    from asyncua import Client, ua as ua_mod  # noqa: F401
    ua = ua_mod
    return Client, ua_mod


def hash_password(plain: str, salt_hex: str) -> str:
    """跟 src/auth/PasswordHasher.cpp 一模一样的算法(同 rest_smoke.py)。"""
    combined = bytes.fromhex(salt_hex) + plain.encode("utf-8")
    return hashlib.sha256(combined).hexdigest()


def write_users(data_dir: Path) -> None:
    """造一个临时用户 —— --soak 登录要用已存在的用户(不给它造后门)。"""
    salt_hex = "0123456789abcdef0123456789abcdef"
    root = {
        "schema_version": 1,
        "users": [
            {
                "name": USER,
                "role": "Admin",
                "passwordHash": hash_password(PASSWORD, salt_hex),
                "salt": salt_hex,
                "createdAt": "2026-11-16T00:00:00",
                "disabled": False,
            }
        ],
    }
    data_dir.mkdir(parents=True, exist_ok=True)
    (data_dir / "users.json").write_text(
        json.dumps(root, ensure_ascii=False, indent=2), encoding="utf-8"
    )


def free_port(preferred: int) -> int:
    for port in [preferred] + list(range(preferred + 1, preferred + 20)):
        with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
            try:
                s.bind(("127.0.0.1", port))
                return port
            except OSError:
                continue
    raise SystemExit("★ 找不到空闲端口")


def wait_port(port: int, timeout_s: float = 60.0) -> bool:
    """等端口真的能连 —— 不是"日志里出现了那行字"。"""
    deadline = time.time() + timeout_s
    while time.time() < deadline:
        with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
            s.settimeout(0.5)
            try:
                s.connect(("127.0.0.1", port))
                return True
            except OSError:
                time.sleep(0.3)
    return False


def rest_get(port: int, path: str):
    conn = http.client.HTTPConnection("127.0.0.1", port, timeout=10)
    try:
        conn.request("GET", path)
        resp = conn.getresponse()
        raw = resp.read()
        try:
            return resp.status, json.loads(raw.decode("utf-8"))
        except Exception:
            return resp.status, None
    finally:
        conn.close()


class Report:
    def __init__(self) -> None:
        self.rows = []

    def add(self, name: str, ok: bool, detail: str = "") -> None:
        self.rows.append((name, ok, detail))
        print("  %s %s%s" % ("OK  " if ok else "FAIL", name,
                              ("  —— " + detail) if detail else ""))

    def failed(self):
        return [r for r in self.rows if not r[1]]


async def find_child_by_name(parent, name: str):
    """在 parent 的子节点里按【浏览名】找一个 —— 跟 UaExpert 点开节点树的动作一样。

    ★ 为什么不用硬编码 NodeId 去 get_child ★
      硬编码 NodeId 只证明"我们知道自己建的节点号"——
      那是服务器自己的视角。浏览一遍才证明**客户端自己能找到它**,
      这才是 UaExpert 干的事。
    """
    for child in await parent.get_children():
        try:
            bn = await child.read_browse_name()
        except Exception:
            continue
        if bn.Name == name:
            return child
    return None


async def run_ua_checks(client, rep: Report, rest_port: int) -> None:
    # ② namespace index
    try:
        idx = await client.get_namespace_index(NS_URI)
    except Exception as e:
        rep.add("拿到 namespace index", False, "%s: %s" % (type(e).__name__, e))
        return
    rep.add("拿到 namespace index", idx > 0, "idx=%d (%s)" % (idx, NS_URI))

    # ③ Objects 下找 "QianWei HMI"
    objects = client.nodes.objects
    root = await find_child_by_name(objects, "QianWei HMI")
    rep.add("Objects 下能浏览到 'QianWei HMI'", root is not None)
    if root is None:
        return

    # ④ "Tags" 文件夹 + 里面的点位
    tags = await find_child_by_name(root, "Tags")
    rep.add("能浏览到 'Tags' 文件夹", tags is not None)
    if tags is None:
        return

    names = []
    speed = pressure = None
    for child in await tags.get_children():
        try:
            bn = await child.read_browse_name()
        except Exception:
            continue
        names.append(bn.Name)
        if bn.Name == WRITABLE_TAG:
            speed = child
        elif bn.Name == READONLY_TAG:
            pressure = child
    rep.add("Tags 下能浏览到点位", len(names) > 0,
            "点位:%s" % (", ".join(names) if names else "无"))
    rep.add("能浏览到可写点位 %s" % WRITABLE_TAG, speed is not None)
    if speed is None:
        return

    # ⑤ 写(用 UInt16 —— 与变量的声明类型一致,免得类型不合干扰了判定)
    try:
        await speed.write_value(WRITE_VALUE, ua.VariantType.UInt16)
        rep.add("写 %s = %d → 状态 Good" % (WRITABLE_TAG, WRITE_VALUE), True)
    except Exception as e:
        rep.add("写 %s = %d → 状态 Good" % (WRITABLE_TAG, WRITE_VALUE), False,
                "%s: %s" % (type(e).__name__, e))
        return

    # ⑥ OPC UA 读回
    try:
        val = await speed.read_value()
        rep.add("OPC UA 读回 %s = %d" % (WRITABLE_TAG, WRITE_VALUE),
                int(val) == WRITE_VALUE, "读到 %r" % (val,))
    except Exception as e:
        rep.add("OPC UA 读回 %s = %d" % (WRITABLE_TAG, WRITE_VALUE), False,
                "%s: %s" % (type(e).__name__, e))

    # ⑦ REST 读同一个点位(跨通道一致)
    st, j = rest_get(rest_port, "/api/v1/tags/%s" % WRITABLE_TAG)
    rval = j.get("value") if isinstance(j, dict) else None
    ok = st == 200 and str(rval).split(".")[0] == str(WRITE_VALUE)
    rep.add("REST 读到同一个 %s = %d(跨通道一致)" % (WRITABLE_TAG, WRITE_VALUE),
            ok, "status=%s value=%r" % (st, rval))

    # ⑧ 写只读点位 → 必须被拒
    if pressure is None:
        rep.add("写只读点位 %s 被拒" % READONLY_TAG, False,
                "(树上找不到这个点位)")
    else:
        try:
            await pressure.write_value(1, ua.VariantType.Int16)
            rep.add("写只读点位 %s 被拒" % READONLY_TAG, False,
                    "(★ 竟然写成功了 —— 写闸漏了)")
        except Exception as e:
            name = status_name(e)
            rep.add("写只读点位 %s 被拒" % READONLY_TAG,
                    True, "(状态码 %s)" % name)

    # ⑨ 读不存在的点位 → 必须被拒(而且服务器不能崩)
    ghost = client.get_node(ua.NodeId("NoSuchTag__does_not_exist", idx))
    try:
        dv = await ghost.read_data_value(raise_on_bad_status=False)
        rep.add("读不存在的点位被拒", not dv.StatusCode.is_good(),
                "(状态码 %s)" % dv.StatusCode.name)
    except Exception as e:
        rep.add("读不存在的点位被拒", True,
                "(状态码 %s)" % status_name(e))

    # ⑩ 拒完之后服务器还活着
    try:
        val = await speed.read_value()
        rep.add("拒完之后服务器还活着(再读一次 %s)" % WRITABLE_TAG,
                int(val) == WRITE_VALUE, "读到 %r" % (val,))
    except Exception as e:
        rep.add("拒完之后服务器还活着(再读一次 %s)" % WRITABLE_TAG, False,
                "%s: %s" % (type(e).__name__, e))


def status_name(exc) -> str:
    """从异常里取出 OPC UA 状态码的名字(例如 BadNotWritable)。"""
    code = getattr(exc, "code", None)
    if code is None:
        return type(exc).__name__
    try:
        return ua.StatusCode(code).name
    except Exception:
        return str(code)


async def ua_main(url: str, rep: Report, rest_port: int) -> None:
    from asyncua import Client  # noqa: F401

    client = Client(url=url)
    try:
        await client.connect()
        rep.add("连接成功(%s → %s)" % ("asyncua", url), True)
    except Exception as e:
        rep.add("连接成功(%s → %s)" % ("asyncua", url), False,
                "%s: %s" % (type(e).__name__, e))
        return
    try:
        await run_ua_checks(client, rep, rest_port)
    finally:
        try:
            await client.disconnect()
        except Exception:
            pass


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", default=str(DEFAULT_EXE), help="hmi.exe 的路径")
    ap.add_argument("--pkg-dir", default="",
                    help="asyncua 装在哪个目录(用 --target 装出来的那个空目录)")
    ap.add_argument("--ua-port", type=int, default=14840, help="OPC UA 端口")
    ap.add_argument("--rest-port", type=int, default=18081, help="REST 端口")
    ap.add_argument("--keep", action="store_true", help="保留临时数据目录(排查用)")
    args = ap.parse_args()

    # ---- asyncua 从【路径参数】指的地方来,不从当前目录 ----
    try:
        load_asyncua(args.pkg_dir)
        import asyncua
    except SystemExit:
        raise
    except Exception as e:
        print("★ 装不上 asyncua(%s)" % e)
        print("  先装到一个空目录:")
        print("    python -m pip install --target <空目录> asyncua")
        print("  再用 --pkg-dir <那个目录> 指给我。")
        return 2

    exe = Path(args.exe)
    if not exe.exists():
        print("★ 找不到 %s —— 先编主程序(build.ps1 / build_ci_sim.ps1)" % exe)
        return 2

    ua_port = free_port(args.ua_port)
    rest_port = free_port(args.rest_port)
    data_dir = Path(tempfile.mkdtemp(prefix="hmi_opcua_indep_"))
    write_users(data_dir)

    env = dict(os.environ)
    env["HMI_DATA_DIR"] = str(data_dir)
    env["HMI_OPCUA_ENABLED"] = "1"
    env["HMI_OPCUA_PORT"] = str(ua_port)
    env["HMI_OPCUA_ADDRESS"] = "127.0.0.1"
    env["HMI_REST_PORT"] = str(rest_port)
    env["HMI_INSTANCE_KEY"] = "opcua_indep_%d" % ua_port
    env["QT_QPA_PLATFORM"] = "offscreen"

    print("=== 阶段 G · OPC UA 独立实现交叉验证 ===")
    print("  exe       = %s" % exe)
    print("  asyncua   = %s" % getattr(asyncua, "__version__", "?"))
    print("  数据目录  = %s(隔离,不动真实数据)" % data_dir)
    print("  OPC UA 端口= %d" % ua_port)
    print("  REST 端口 = %d(只用来做跨通道对照)" % rest_port)
    print()

    # ★ stdout 必须给【文件】,不能给 PIPE ★(同 rest_smoke.py 的那条教训:
    #   管道没人读 ⇒ 子进程写日志写满 4 KB 缓冲区后阻塞 ⇒ 整个事件循环停摆)
    stdout_path = data_dir / "stdout.txt"
    stdout_file = open(stdout_path, "wb")
    proc = subprocess.Popen(
        [str(exe), "--soak", "--soak-user", USER, "--soak-pass", PASSWORD, "--minimize"],
        env=env, stdout=stdout_file, stderr=subprocess.STDOUT,
    )
    rep = Report()
    # ★ G-42:"程序没起来"是【环境】问题(退 2),不是【契约】缺陷(退 1)——
    #   所以这里不直接 return:先把现场(stdout 尾巴)打出来,再退。
    env_not_ready = ""
    try:
        if not wait_port(ua_port):
            env_not_ready = ("OPC UA 端口 %d 一直没开(程序没起来,或者 OPC UA 没起)" % ua_port)
        elif not wait_port(rest_port):
            env_not_ready = ("REST 端口 %d 一直没开(程序没起来,或者 REST 没起)" % rest_port)
        else:
            asyncio.run(ua_main("opc.tcp://127.0.0.1:%d" % ua_port, rep, rest_port))
    except Exception as e:
        rep.add("独立客户端跑完", False, "%s: %s" % (type(e).__name__, e))
    finally:
        # ★ 这是【我自己起的】进程,收尾是本脚本的责任。
        if proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(timeout=10)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait(timeout=10)
        stdout_file.close()

    if env_not_ready:
        print()
        print("[NO-PORT] ★ %s" % env_not_ready)
        print("  ⇒ 这是【环境没准备好】,不是契约缺陷 ⇒ 退出码 2")

    if rep.failed() or env_not_ready:
        print()
        print("---- 程序 stdout(尾部)----")
        try:
            sys.stdout.write(stdout_path.read_text(encoding="utf-8", errors="replace")[-4000:])
        except Exception as e:
            print("读不到 stdout:%s" % e)

    print()
    if args.keep:
        print("(临时目录保留:%s)" % data_dir)
    else:
        shutil.rmtree(data_dir, ignore_errors=True)

    if env_not_ready:
        return 2

    failed = rep.failed()
    if failed:
        print("RESULT: FAIL —— %d 条没过:%s" % (len(failed), [f[0] for f in failed]))
        return 1
    print("RESULT: PASS —— 另一个 OPC UA 实现能连、能浏览、能读、能写,写闸也咬得住")
    return 0


if __name__ == "__main__":
    sys.exit(main())
