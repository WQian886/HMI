#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""patch_open62541_win32.py —— open62541 合并版的 Windows 架构补丁(可复现)

背景
----
open62541 官方 release 资产里的合并版是【按 POSIX 编的】:
头文件第 50 行 `#define UA_ARCHITECTURE_POSIX` ⇒ 它去 include <pthread.h>,
MSVC 下直接编不过。

实测(2026-11-13):把这个宏换成 `UA_ARCHITECTURE_WIN32` 之后,
【一行都不用改别的】整个库就编过了 —— 因为合并版里 Windows 分支本来就在:
锁(CRITICAL_SECTION)、时钟(Windows 版内联实现)、事件循环
(POSIX||WIN32 守卫)全都带着。唯独"选哪个架构"这个宏被烤成了 POSIX。

这个脚本做两件事:
  · --verify : 校验入库的那份头文件确实打了补丁,且补丁内容只有这一行
  · --apply <头文件路径> : 给 freshly 下载的原始头文件打补丁(幂等)

★ 判据是【哈希】不是"看着像" —— 上游哪天换了行数/换了宏名,
  这里的期望值对不上就会报错,而不是"默默打不上"。
  仓库里真正被依赖的判据是 tst_OpcUaVendor(见 hmi/tests/)。

用法
----
    python -X utf8 -I scripts/patch_open62541_win32.py --verify
    python -X utf8 -I scripts/patch_open62541_win32.py --apply <open62541.h>

★ -X utf8 必须在 -I 前面:-I 会让 PYTHONIOENCODING 失效,
  脚本里的中文会炸(cp936)。
"""

import argparse
import hashlib
import os
import sys

# ---- 期望值(2026-11-13 实测) ----
SHA256_ORIGINAL = "88C27CA4D5A620F70CE41CEBA89A1022A860460DEFA98F7C961A5130B4C7EBA8"
SHA256_PATCHED = "0A66CA92252A47E09DA9B6DAD064CF9D53A00FBDBA50C7F60A788DD7BE784240"

# ★ 2026-11-16:哈希判定改成【行尾无关】★
#   实测事故(2026-11-16):本仓库 core.autocrlf=true,而入库的头文件是
#   【从上游解压来的纯 LF】(没有 NUL ⇒ git 认它是文本)⇒
#   **CI 上 checkout 会把它写成 CRLF**。
#   而下面的哈希是【按原始字节】算的 ⇒ CI 上必然对不上 ⇒ tst_OpcUaVendor 红。
#   本机永远绿 —— 因为本机工作区从没被重新 checkout 过。
#   (这是本仓库第二次栽在"本地绿 ≠ CI 绿"上;第一次是 .ps1 的行尾。)
#
#   ⇒ 判定改用【规范化行尾(CRLF→LF)后的哈希】:内容一致就算过。
#     要"连行尾都一样",那是【落盘形态】的事,由 .gitattributes 的 `-text` 负责
#     (见 .gitattributes 里 2026-11-16 那段)—— 两件事分开管,各管各的。
#     内容被改过一个字节 ⇒ 规范化哈希照样对不上 ⇒ 判据照样会红。
SHA256_NORMALIZED_NOTE = "内容一致(行尾已规范化)"

# 原始行 → 补丁后行。两行都【整行】匹配,不做模糊替换。
LINE_ORIGINAL = "#define UA_ARCHITECTURE_POSIX"
LINE_PATCHED = "#define UA_ARCHITECTURE_WIN32"

REPO_HEADER = os.path.join(
    os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
    "hmi", "3rdparty", "open62541", "open62541.h",
)


def sha256_of(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest().upper()


def sha256_of_normalized(path):
    """【行尾无关】的 SHA256:先把 CRLF 统一成 LF,再算哈希。

    为什么需要它:git 的 core.autocrlf=true 会把【文本】文件在 checkout 时
    写成 CRLF ⇒ 同一个文件在两台机器上字节不同 ⇒ 按原始字节算的哈希判据
    在两台机器上给出相反答案(本仓库已经在这上面栽过一次)。
    ⇒ 内容判定用这个;落盘形态判定交给 .gitattributes。
    """
    with open(path, "rb") as f:
        raw = f.read()
    return hashlib.sha256(raw.replace(b"\r\n", b"\n")).hexdigest().upper()


def read_text(path):
    with open(path, "rb") as f:
        raw = f.read()
    # 合并版是纯 ASCII;用 latin-1 往返不会动任何字节
    return raw.decode("latin-1"), raw


def write_text(path, text):
    with open(path, "wb") as f:
        f.write(text.encode("latin-1"))


def apply_patch(path):
    """打补丁。返回 (状态说明, 是否成功)。幂等。"""
    text, raw = read_text(path)
    digest = sha256_of_normalized(path)

    if digest == SHA256_PATCHED:
        return "已经打过补丁(哈希与入库版一致),不用动", True

    # ★ 行尾先统一成 LF ★
    #   上游那份是纯 LF,但万一拿到的是 CRLF 版(比如别人从 Windows 上传上来的),
    #   直接 split/join 会得到"CRLF 与 LF 混着"的文件 ⇒ 那才是真的写坏了。
    #   ⇒ 逐行去掉行尾的 CR,写出去就是干净的 LF。
    lines = [l.rstrip("\r") for l in text.split("\n")]
    hits = [i for i, l in enumerate(lines) if l.strip() == LINE_ORIGINAL]
    if not hits:
        return ("★ 找不到 %r 这一行 —— 上游可能改了宏名或行文。"
                "先看清楚再改脚本,不要瞎替换。" % LINE_ORIGINAL), False
    if len(hits) > 1:
        return "★ 这一行出现了 %d 次,不敢自动改(会改错地方)" % len(hits), False

    i = hits[0]
    indent = lines[i][:len(lines[i]) - len(lines[i].lstrip())]
    lines[i] = indent + LINE_PATCHED
    write_text(path, "\n".join(lines))

    new_digest = sha256_of_normalized(path)
    if new_digest != SHA256_PATCHED:
        return ("★ 打完之后哈希是 %s,跟入库版的 %s 对不上 —— "
                "说明原始文件跟本脚本预期的不是同一份,已改动的文件请人工核对"
                % (new_digest, SHA256_PATCHED)), False
    return "补丁已应用(第 %d 行),哈希与入库版一致" % (i + 1), True


def verify(path):
    """校验入库的那份。返回 (说明, 是否通过)。"""
    if not os.path.isfile(path):
        return "★ 找不到 %s" % path, False

    # ★ 判定用【规范化行尾】的哈希 ★(见文件头 2026-11-16 那段)
    digest = sha256_of_normalized(path)
    raw_digest = sha256_of(path)
    problems = []
    if digest != SHA256_PATCHED:
        problems.append("规范化行尾后哈希是 %s,期望 %s" % (digest, SHA256_PATCHED))

    text, _ = read_text(path)
    lines = text.split("\n")
    posix = [i + 1 for i, l in enumerate(lines) if l.strip() == LINE_ORIGINAL]
    win32 = [i + 1 for i, l in enumerate(lines) if l.strip() == LINE_PATCHED]
    if posix:
        problems.append("第 %s 行还留着 POSIX 那行" % posix)
    if not win32:
        problems.append("找不到 WIN32 那行")

    if problems:
        return "★ " + ";".join(problems), False
    note = ""
    if raw_digest != SHA256_PATCHED:
        # 内容一样、行尾不一样 —— 这是【落盘形态】的差异,不是内容被改了。
        # (真被改过一个字节 ⇒ 规范化哈希也对不上 ⇒ 上面已经红了。)
        note = " ★注意:字节级哈希与入库版不同(行尾不同,内容一致)"
    return ("OK 哈希与行内容都对上了(WIN32 那行在第 %s 行)%s"
            % (", ".join(str(x) for x in win32), note)), True


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--verify", action="store_true",
                    help="校验仓库里入库的那份头文件")
    ap.add_argument("--apply", metavar="HEADER",
                    help="给指定的 open62541.h 打补丁(幂等)")
    args = ap.parse_args()

    did_something = False
    ok = True

    if args.apply:
        did_something = True
        msg, good = apply_patch(args.apply)
        print(msg)
        ok = ok and good

    if args.verify or not did_something:
        msg, good = verify(REPO_HEADER)
        print(msg)
        ok = ok and good

    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
