#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""check_opcua_vendor.py —— 阶段 G·G1:入库的 OPC UA 第三方件【是不是还认得出来】(2026-11-16)

为什么需要它
------------
阶段 G·G1 把 open62541 + mbedTLS **vendor 进仓库**(合并版源码,构建期零网络)。
这带来一个别的阶段没有的风险:**仓库里躺着两份【别人家的】源码**,
而它们"坏掉"的现场表现极其难查:

  · open62541 官方 release 的合并版是【按 POSIX 编的】——
    头文件第 50 行 `#define UA_ARCHITECTURE_POSIX` ⇒ 它去 include <pthread.h>,
    MSVC 下直接编不过。
    ⇒ 仓库里这份【必须】是打了 Windows 补丁的那一份
      (补丁脚本:scripts/patch_open62541_win32.py)。
    ★ 现场表现:换台机器 / 重新下载 / 有人手抖 checkout 了一个旧版本
      ⇒ 编不过,而且报错信息("找不到 pthread.h")完全指不到真正的病因。

  · mbedTLS 的 PSA / TLS / Net 是【开着也没用】的(见 mb_user_config.h 的注释),
    而开着 PSA 还会引出一串强制依赖 ⇒ 裁剪配置必须是【那一份】,
    不是"随便一份 mbedtls_config.h"。

  · ★ 最阴的一条:open62541 和 mbedTLS 【两边必须用同一份配置】
    (MBEDTLS_USER_CONFIG_FILE)。不一致 ⇒ 结构体布局不一样 ⇒
    **编译期完全无感,运行时炸**。
    而"两边一致"这件事靠的是【主工程和测试工程共用同一份 cmake/OpcUa.cmake】——
    哪天有一边忘了 include,或者自己又抄了一份,漂移就来了。

⇒ 这条判据守着上面四件事。它是**纯静态**的:不编译、不起服务器,
  跑一次几毫秒 ⇒ 可以进流水线。

用法
----
    python -X utf8 -I scripts/check_opcua_vendor.py
退出码:0 全过 / 1 有断言没过
"""

import io
import os
import re
import sys

SCRIPTS = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(SCRIPTS)
HMI = os.path.join(ROOT, "hmi")
VENDOR = os.path.join(HMI, "3rdparty")

fails = []


def check(label, cond, detail=""):
    print("  %s %s %s" % ("OK  " if cond else "FAIL", label, detail))
    if not cond:
        fails.append(label)


def read(path):
    with io.open(path, encoding="utf-8", errors="replace") as f:
        return f.read()


print("=== ① open62541:合并版是不是【打了 Windows 补丁】的那一份 ===")
hdr = os.path.join(VENDOR, "open62541", "open62541.h")
src = os.path.join(VENDOR, "open62541", "open62541.c")
check("open62541.h 在库", os.path.isfile(hdr))
check("open62541.c 在库", os.path.isfile(src))

if os.path.isfile(hdr):
    text = read(hdr)
    posix = [i + 1 for i, l in enumerate(text.split("\n"))
              if l.strip() == "#define UA_ARCHITECTURE_POSIX"]
    win32 = [i + 1 for i, l in enumerate(text.split("\n"))
             if l.strip() == "#define UA_ARCHITECTURE_WIN32"]
    check("没有 POSIX 架构行", not posix,
          "(残留行号:%s)" % posix if posix else "")
    check("有 WIN32 架构行", bool(win32),
          "(行号:%s)" % (win32[0] if win32 else "无"))
    # 哈希这一条交给补丁脚本自己判(它带着期望值)
    sys.path.insert(0, SCRIPTS)
    try:
        import patch_open62541_win32 as p
        msg, good = p.verify(hdr)
        check("open62541.h 哈希与入库版一致", good, "(%s)" % msg)
    except Exception as e:
        check("open62541.h 哈希与入库版一致", False, "(核对脚本自己挂了:%s)" % e)

if os.path.isfile(src):
    st = os.stat(src)
    check("open62541.c 是合并版(> 10 MB)", st.st_size > 10 * 1024 * 1024,
          "(%.1f MB)" % (st.st_size / 1024.0 / 1024.0))
    text = read(src)
    for sym in ("UA_Server_newWithConfig", "UA_Server_run_iterate",
                "UA_Client_newWithConfig", "UA_Server_setVariableNode_callbackValueSource"):
        check("open62541.c 里有 %s" % sym, sym in text)

print()
print("=== ② mbedTLS:裁剪配置是不是【那一份】 ===")
mb = os.path.join(VENDOR, "mbedtls")
cfg = os.path.join(mb, "mb_user_config.h")
check("mb_user_config.h 在库", os.path.isfile(cfg))
lib = os.path.join(mb, "library")
cs = [f for f in os.listdir(lib)] if os.path.isdir(lib) else []
cs = [f for f in cs if f.endswith(".c")]
check("mbedTLS 源码在库(> 50 个 .c)", len(cs) > 50, "(%d 个)" % len(cs))

if os.path.isfile(cfg):
    text = read(cfg)
    # ★ 这几个 #undef 必须都在:PSA 关了之后 LMS/LMOTS 和 TLS 三件套
    #   【必须】一起关(见 mbedtls/check_config.h 的强制依赖)。
    for macro in ("MBEDTLS_PSA_CRYPTO_C", "MBEDTLS_SSL_TLS_C",
                  "MBEDTLS_NET_C", "MBEDTLS_LMS_C"):
        check("配置里 #undef %s" % macro,
              re.search(r"^\s*#\s*undef\s+%s\s*$" % macro, text, re.M) is not None)

print()
print("=== ③ 两边必须用【同一份】 cmake/OpcUa.cmake ===")
cmake_ua = os.path.join(HMI, "cmake", "OpcUa.cmake")
check("cmake/OpcUa.cmake 在库", os.path.isfile(cmake_ua))
main_cm = os.path.join(HMI, "CMakeLists.txt")
test_cm = os.path.join(HMI, "tests", "CMakeLists.txt")
for name, path in (("主工程", main_cm), ("测试工程", test_cm)):
    text = read(path)
    check("%s include 了 cmake/OpcUa.cmake" % name,
          "cmake/OpcUa.cmake" in text)
    check("%s 链了 hmi_opcua" % name, "hmi_opcua" in text)

if os.path.isfile(cmake_ua):
    text = read(cmake_ua)
    # ★ 宏名必须跟磁盘上的文件名【一模一样】——
    #   名字对不上 ⇒ mbedTLS 静默地用【默认配置】编译
    #   ⇒ 结构体布局跟 open62541 那侧不一致 ⇒ 运行时炸,编译期无感。
    m = re.search(r"MBEDTLS_USER_CONFIG_FILE\s*=\s*\"([^\"]+)\"", text)
    got = m.group(1) if m else None
    check("OpcUa.cmake 里的用户配置文件名有值", bool(got), "(%s)" % got)
    if got:
        check("用户配置文件真的存在: %s" % got,
              os.path.isfile(os.path.join(mb, got)))
    # 系统库一个都不能少(少一个就是 LNK2019)
    for libname in ("ws2_32", "iphlpapi", "crypt32", "bcrypt", "advapi32"):
        check("OpcUa.cmake 链了 %s" % libname, libname in text)

print()
print("=== ④ 判据本身在册(别让文档说谎) ===")
# patch_open62541_win32.py 的文件头写着"判据是 tst_OpcUaVendor"——
# 那条判据必须真的存在,否则这句话就是在骗人。
try:
    cm = read(test_cm)
    check("测试工程里登记了 tst_OpcUaVendor", "tst_OpcUaVendor" in cm)
except Exception as e:
    check("测试工程里登记了 tst_OpcUaVendor", False, "(读不到:%s)" % e)

print()
print("=== ⑤ vendor 目录不会被行尾转换(哈希判据的前提) ===")
# ★ 2026-11-16:这一整段是【实测出来的 CI 事故】留下的 ★
#   vendor 文件是从上游压缩包解压来的【纯 LF】,而仓库 core.autocrlf=true
#   ⇒ git 认它们是【文本】⇒ **CI 上 checkout 会把它们写成 CRLF**
#   ⇒ 按字节算的哈希判据在 CI 上必然对不上(tst_OpcUaVendor 红),
#     而本机永远绿 —— 因为本机工作区从没被重新 checkout 过。
#   实测:checkout 后 2,838,161 → 2,885,950 字节,SHA256 0A66CA92… → 02895E03…。
#   ⇒ .gitattributes 必须给这两个目录标 `-text`(不做任何行尾转换)。
#   这里让 `git check-attr` 亲口回答,不自己解析 .gitattributes 的语法。
import subprocess
import tempfile
import shutil


def git_output(*args):
    p_run = subprocess.run(["git", "-C", ROOT] + list(args),
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if p_run.returncode != 0:
        raise RuntimeError(p_run.stderr.decode("utf-8", "replace").strip())
    return p_run.stdout.decode("utf-8", "replace")


try:
    tracked = git_output("ls-files", "--cached", "--", ".gitattributes")
    check(".gitattributes 在索引里(规则要跟着提交走)",
          ".gitattributes" in tracked,
          "(只有工作区里有 ⇒ 别的机器上这条规则不存在)")

    probes = [
        os.path.join(VENDOR, "open62541", "open62541.h"),
        os.path.join(VENDOR, "open62541", "open62541.c"),
        os.path.join(VENDOR, "mbedtls", "mb_user_config.h"),
    ]
    probes = [os.path.relpath(x, ROOT).replace("\\", "/") for x in probes]
    attrs = git_output("check-attr", "text", "--", *probes)
    bad = []
    for ln in attrs.splitlines():
        parts = ln.rsplit(": ", 2)
        if len(parts) != 3:
            continue
        # `-text` ⇒ git 回答 "unset"(不做任何行尾转换)
        if parts[2] != "unset":
            bad.append("%s=%s" % (parts[0], parts[2]))
    check("vendor 目录标了 -text(不会被行尾转换)", not bad,
          "(没标 ⇒ CI 上 checkout 会改字节,哈希判据在 CI 上必然红:%s)"
          % (", ".join(bad) or "无"))
except Exception as e:
    check("vendor 目录标了 -text(不会被行尾转换)", False,
          "(问不到 git:%s)" % e)

print()
print("=== ⑥ 判据自检:它到底咬不咬? ===")
# ★ 判据自己也得能被证伪 ★
#   性质一:只改行尾 ⇒ 结论必须【不变】
#           (这正是 2026-11-16 那次事故的正解 —— 判定要【行尾无关】)
#   性质二:改内容   ⇒ 结论必须【变红】
#           (不然这条判据就是摆设:它既不误报,也得真抓)
#   两条都在【临时目录】里做,不动仓库里的文件。
try:
    sys.path.insert(0, SCRIPTS)
    import patch_open62541_win32 as pp

    hdr_path = os.path.join(VENDOR, "open62541", "open62541.h")
    if not os.path.isfile(hdr_path):
        check("判据自检", False, "(找不到 %s)" % hdr_path)
    else:
        with open(hdr_path, "rb") as f:
            raw = f.read()
        tmpdir = tempfile.mkdtemp(prefix="opcua_vendor_selftest_")
        try:
            crlf_path = os.path.join(tmpdir, "crlf.h")
            with open(crlf_path, "wb") as f:
                f.write(raw.replace(b"\r\n", b"\n").replace(b"\n", b"\r\n"))
            base_good = pp.verify(hdr_path)[1]
            crlf_good = pp.verify(crlf_path)[1]
            check("只改行尾,结论不变", base_good == crlf_good,
                  "(仓库里那份=%s,CRLF 版=%s)" % (base_good, crlf_good))

            tampered_path = os.path.join(tmpdir, "tampered.h")
            with open(tampered_path, "wb") as f:
                f.write(raw.replace(b"#define UA_ARCHITECTURE_WIN32",
                                    b"#define UA_ARCHITECTURE_POSIX"))
            tampered_good = pp.verify(tampered_path)[1]
            check("改内容(把 WIN32 改回 POSIX),判据变红", not tampered_good,
                  "(篡改版判定=%s)" % tampered_good)
        finally:
            shutil.rmtree(tmpdir, ignore_errors=True)
except Exception as e:
    check("判据自检", False, "(自检自己挂了:%s)" % e)

print()
if not fails:
    print("RESULT: PASS —— 入库的 OPC UA 第三方件认得出来、两边用同一份配置")
    sys.exit(0)
print("RESULT: FAIL -> %s" % fails)
sys.exit(1)
