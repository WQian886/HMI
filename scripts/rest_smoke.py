#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""rest_smoke.py —— 阶段 G · REST/OpenAPI 的【真程序端到端】冒烟(2026-11-13)

为什么需要它
------------
tst_RestServer / tst_OpenApiDoc 测的是【库】:
    起一个 RestServer 对象,往它上面发 HTTP 请求。
它们证明的是"这个类本身是对的"。

但真正会出事的那个地方是 **接线**:
    main.cpp 里那几行 —— 窗口的变量表有没有真的交给 RestApi、
    UserManager 有没有真的接上、token 表落在哪个目录、
    端口起没起、起在哪个地址。
这三段代码【一行单测都覆盖不到】(main.cpp 不在 hmi_core 里,单测根本编不进去)。

★ 所以这个脚本起的是【真的 hmi.exe】 ★
  隔离办法:HMI_DATA_DIR(全仓库认的唯一隔离口,见 src/util/Paths.h)
           + HMI_REST_PORT(自己挑一个空闲端口)
           + HMI_INSTANCE_KEY(单实例锁的键,免得跟正在跑的实例打架)
  用户是自己造出来的(users.json + 同一个 PasswordHasher 算法),
  不碰真实的数据目录。

它查什么
--------
    ① GET  /api/v1/health        → 200 + JSON
    ② GET  /api/v1/tags          → 200 + JSON + 有点位
    ③ GET  /api/v1/tags/<name>   → 200 + JSON
    ④ GET  /api/v1/openapi.json  → 200 + openapi 3.0.x
    ⑤ GET  /api/v1/docs          → 200 + HTML
    ⑥ GET  /api/v1/没有这个      → 404 + JSON(不是 HTML)
    ⑦ POST /api/v1/tags/<name>/value 【不带 token】 → 401
    ⑧ POST /api/v1/auth/token    → 201 + 明文 token
    ⑨ POST /api/v1/tags/<name>/value 【带 token】  → 200 + 值真的变了
    ⑩ GET  /api/v1/auth/tokens   → 200 + 列出自己的 token

用法
----
    python -X utf8 -I scripts/rest_smoke.py
    python -X utf8 -I scripts/rest_smoke.py --exe hmi/out/build/debug/hmi.exe --port 18080

退出码:0 全过 / 1 有检查没过
"""
import argparse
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
from urllib.parse import quote

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_EXE = ROOT / "hmi" / "out" / "build" / "debug" / "hmi.exe"

USER = "restsmoke"
PASSWORD = "RestSmoke#2026"


def hash_password(plain: str, salt_hex: str) -> str:
    """跟 src/auth/PasswordHasher.cpp 一模一样的算法。

    ★ 复制算法而不是调用程序: PasswordHasher 在 hmi_core 里,
      理论上可以编个小工具调它 —— 但那要多一个编译目标、多一份依赖,
      而这个算法只有两行,复制一份更好维护(改算法时两边一起改)。
    """
    combined = bytes.fromhex(salt_hex) + plain.encode("utf-8")
    return hashlib.sha256(combined).hexdigest()


def write_users(data_dir: Path) -> None:
    salt_hex = "0123456789abcdef0123456789abcdef"
    root = {
        "schema_version": 1,
        "users": [
            {
                "name": USER,
                "role": "Admin",
                "passwordHash": hash_password(PASSWORD, salt_hex),
                "salt": salt_hex,
                "createdAt": "2026-11-13T00:00:00",
                "disabled": False,
            }
        ],
    }
    data_dir.mkdir(parents=True, exist_ok=True)
    (data_dir / "users.json").write_text(
        json.dumps(root, ensure_ascii=False, indent=2), encoding="utf-8"
    )


def free_port(preferred: int) -> int:
    """挑一个能用的端口。优先用命令行给的,占了就换一个。"""
    for port in [preferred] + list(range(preferred + 1, preferred + 20)):
        with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
            try:
                s.bind(("127.0.0.1", port))
                return port
            except OSError:
                continue
    raise SystemExit("★ 找不到空闲端口")


def wait_port(port: int, timeout_s: float = 40.0) -> bool:
    """等 REST 服务把端口开出来。

    ★ 判据是【端口真的能连】,不是【日志里出现了那行字】——
      后者只说明代码走到那儿了,前者才说明它真的在服务。
    """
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


class Client:
    def __init__(self, port: int) -> None:
        self.port = port

    def request(self, method: str, path: str, body=None, token=None):
        conn = http.client.HTTPConnection("127.0.0.1", self.port, timeout=10)
        headers = {}
        payload = None
        if body is not None:
            payload = json.dumps(body).encode("utf-8")
            headers["Content-Type"] = "application/json"
        if token:
            headers["Authorization"] = "Bearer " + token
        try:
            conn.request(method, path, body=payload, headers=headers)
            resp = conn.getresponse()
            raw = resp.read()
            return resp.status, resp.getheader("Content-Type") or "", raw
        finally:
            conn.close()


def jload(raw: bytes):
    try:
        return json.loads(raw.decode("utf-8"))
    except Exception:
        return None


class Report:
    def __init__(self) -> None:
        self.rows = []

    def add(self, name: str, ok: bool, detail: str = "") -> None:
        self.rows.append((name, ok, detail))
        print("  %s %s%s" % ("OK  " if ok else "FAIL", name,
                              ("  —— " + detail) if detail else ""))

    def failed(self):
        return [r for r in self.rows if not r[1]]


def run_checks(client: Client, rep: Report) -> None:
    # ① health
    st, ct, raw = client.request("GET", "/api/v1/health")
    j = jload(raw)
    rep.add("GET /api/v1/health → 200 JSON", st == 200 and "json" in ct and j is not None,
            "status=%s ct=%s" % (st, ct))

    # ② tags
    st, ct, raw = client.request("GET", "/api/v1/tags")
    j = jload(raw)
    n = j.get("count", 0) if isinstance(j, dict) else 0
    rep.add("GET /api/v1/tags → 200 JSON 且有点位", st == 200 and "json" in ct and n > 0,
            "status=%s count=%s" % (st, n))

    # ③ 单个点位
    st, ct, raw = client.request("GET", "/api/v1/tags/Speed")
    j = jload(raw)
    rep.add("GET /api/v1/tags/Speed → 200 JSON", st == 200 and isinstance(j, dict) and "value" in j,
            "status=%s" % st)

    # ④ OpenAPI
    st, ct, raw = client.request("GET", "/api/v1/openapi.json")
    j = jload(raw)
    ver = j.get("openapi", "") if isinstance(j, dict) else ""
    rep.add("GET /api/v1/openapi.json → 200 + openapi 3.0.x",
            st == 200 and ver.startswith("3.0"), "status=%s openapi=%s" % (st, ver))

    # ⑤ HTML 文档页
    st, ct, raw = client.request("GET", "/api/v1/docs")
    rep.add("GET /api/v1/docs → 200 HTML", st == 200 and "html" in ct.lower(),
            "status=%s ct=%s" % (st, ct))

    # ⑥ 未知路径 → 404 + JSON
    #   ★ 路径里的中文要 percent-encode:http.client 只接受 ASCII 的请求行。
    #     这里故意用中文路径 —— 顺带证明"非 ASCII 的路径"也是 404 而不是崩溃。
    unknown = quote("/api/v1/根本没有这个")
    st, ct, raw = client.request("GET", unknown)
    j = jload(raw)
    rep.add("GET 未知路径 → 404 JSON", st == 404 and "json" in ct and j is not None,
            "status=%s ct=%s" % (st, ct))

    # ⑦ 不带 token 的写 → 401
    st, ct, raw = client.request("POST", "/api/v1/tags/Speed/value", {"value": 1234})
    j = jload(raw)
    code = ""
    if isinstance(j, dict) and isinstance(j.get("error"), dict):
        code = j["error"].get("code", "")
    rep.add("POST 写(不带 token) → 401", st == 401, "status=%s code=%s" % (st, code))

    # ⑧ 申 token
    st, ct, raw = client.request("POST", "/api/v1/auth/token",
                                 {"username": USER, "password": PASSWORD})
    j = jload(raw)
    token = j.get("token", "") if isinstance(j, dict) else ""
    rep.add("POST /api/v1/auth/token → 201 + 明文 token",
            st == 201 and bool(token), "status=%s" % st)

    # ⑨ 带 token 的写 → 200 + 值真的变了
    st, ct, raw = client.request("POST", "/api/v1/tags/Speed/value",
                                 {"value": 1234}, token=token)
    j = jload(raw)
    newval = ""
    if isinstance(j, dict) and isinstance(j.get("tag"), dict):
        newval = j["tag"].get("value", "")
    rep.add("POST 写(带 token) → 200 且值=1234",
            st == 200 and str(newval) == "1234", "status=%s value=%s" % (st, newval))

    # ⑩ 列出自己的 token
    st, ct, raw = client.request("GET", "/api/v1/auth/tokens", token=token)
    j = jload(raw)
    n = j.get("count", 0) if isinstance(j, dict) else 0
    rep.add("GET /api/v1/auth/tokens → 200 且列出 1 把", st == 200 and n == 1,
            "status=%s count=%s" % (st, n))


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", default=str(DEFAULT_EXE), help="hmi.exe 的路径")
    ap.add_argument("--port", type=int, default=18080, help="REST 端口(被占就顺延)")
    ap.add_argument("--keep", action="store_true", help="保留临时数据目录(排查用)")
    args = ap.parse_args()

    exe = Path(args.exe)
    if not exe.exists():
        print("★ 找不到 %s —— 先编主程序(build.ps1)" % exe)
        return 1

    port = free_port(args.port)
    data_dir = Path(tempfile.mkdtemp(prefix="hmi_rest_smoke_"))
    write_users(data_dir)

    env = dict(os.environ)
    env["HMI_DATA_DIR"] = str(data_dir)
    env["HMI_REST_PORT"] = str(port)
    env["HMI_INSTANCE_KEY"] = "rest_smoke_%d" % port
    env["QT_QPA_PLATFORM"] = "offscreen"

    print("=== 阶段 G · REST 端到端冒烟 ===")
    print("  exe      = %s" % exe)
    print("  数据目录 = %s(隔离,不动真实数据)" % data_dir)
    print("  REST 端口= %d" % port)
    print()

    # ★★  stdout 必须给【文件】,不能给 PIPE ★★
    #
    #   给 PIPE 而不读它 = 把子进程堵死。
    #   Windows 的匿名管道缓冲区只有 4 KB 左右,子进程每写一行日志就往 stderr
    #   (这里被合并到 stdout)写一份 —— 缓冲区一满,write() 阻塞,
    #   而 write 是在主线程里做的 ⇒ 【整个事件循环停摆】,
    #   HTTP 请求没人处理,现场表现是"请求超时",而服务本身一点毛病没有。
    #
    #   ★ 这个坑第一次撞上时我怀疑的是"body 没送到"和"token 签发死锁",
    #     查了两圈 —— 真因是【本脚本自己的 bug】:管道没人读。
    #     判据是:同一个请求,程序跑久了就正常、刚起来就超时 ⇒ 不是业务逻辑。
    stdout_path = data_dir / "stdout.txt"
    stdout_file = open(stdout_path, "wb")
    proc = subprocess.Popen(
        [str(exe), "--soak", "--soak-user", USER, "--soak-pass", PASSWORD, "--minimize"],
        env=env, stdout=stdout_file, stderr=subprocess.STDOUT,
    )
    rep = Report()
    try:
        if not wait_port(port):
            print("★ 端口 %d 一直没开 —— 程序没起来,或者 REST 没起" % port)
            return 1

        run_checks(Client(port), rep)
    except Exception as e:
        rep.add("冒烟过程没跑完", False, "%s: %s" % (type(e).__name__, e))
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

    # 失败时把现场摊出来:程序自己的 stdout + 日志目录
    if rep.failed():
        print()
        print("---- 程序 stdout(尾部)----")
        try:
            text = stdout_path.read_text(encoding="utf-8", errors="replace")
            sys.stdout.write(text[-4000:])
        except Exception as e:
            print("读不到 stdout:%s" % e)
        logs = data_dir / "logs"
        if logs.exists():
            for f in sorted(logs.glob("*.log")):
                print("---- %s ----" % f)
                sys.stdout.write(f.read_text(encoding="utf-8", errors="replace")[-4000:])

    print()
    if args.keep:
        print("(临时目录保留:%s)" % data_dir)
    else:
        shutil.rmtree(data_dir, ignore_errors=True)

    failed = rep.failed()
    if failed:
        print("RESULT: FAIL —— %d 条没过:%s" % (len(failed), [f[0] for f in failed]))
        return 1
    print("RESULT: PASS —— 真程序上的 REST 全链路(读/鉴权/写/文档)都通")
    return 0


if __name__ == "__main__":
    sys.exit(main())
