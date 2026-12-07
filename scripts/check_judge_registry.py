#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""check_judge_registry.py —— 【独立裁判】的登记状态判据(2026-11-17 加,G-42)

为什么需要它
------------
阶段 G 收口后补了两个【独立裁判】:

  · scripts/opcua_indep_check.py      —— asyncua(跟 open62541 毫无血缘)当客户端
                                          打【真的 hmi.exe】(12 项)。G-39 就是它抓出来的。
  · scripts/openapi_contract_check.py —— openapi-spec-validator 校验整份 OpenAPI
                                          文档 + jsonschema 把真程序每个响应当场
                                          按文档里的 schema 验一遍(23 项)。G-41 就是它抓出来的。

★ 它们确实抓得到真 bug —— 但【抓得到】不等于【一直在跑】 ★
  ① 它们要第三方包(asyncua / openapi-spec-validator / jsonschema),
     装在【空目录】里用 --pkg-dir 指进去 —— 而仓库的 CI 是
     "构建期零网络、零 Python、零构建依赖" ⇒ 流水线里本来没有它们的位置;
  ② 于是它们只存在于文档里 ⇒ 谁想得起就手动跑一次 ⇒ 【会腐烂】:
     裁判自己坏了(依赖升级、接口变了、程序改了)没人知道,
     直到下一次真出事才发现它早就不灵了。
  ⇒ G-42 补了 scripts/run_independent_judges.ps1(一条命令跑完两个),
     并把它接进了 .github/workflows/build.yml。

★ 那这条判据守的是什么 ★
  "接进 CI"是一句【承诺】,承诺会烂掉:有人改了裁判却忘了改 runner、
  有人把 runner 从流水线里删掉、有人新写了一个裁判却忘了登记 ——
  这些都不会报错,只会让"独立裁判"慢慢变成"文档里的一句话"。

  所以这条判据定的规矩跟 check_negctl_registry.py 是同一族:
  **不许【既不跑也不说】**。具体是:

    ① 裁判脚本要在文件头写一行机器可读的声明:
           # JUDGE: independent
           # JUDGE-CLI: --exe --pkg-dir
           # JUDGE-EXIT: 0=pass 1=defect 2=env-not-ready
       —— 声明了"我是个独立裁判、我怎么被调用、我的退出码什么意思";
    ② 每个声明过的裁判,必须被 scripts/run_independent_judges.ps1 调用;
    ③ runner 必须被 .github/workflows/build.yml 调用;
    ④ workflow 必须把退出码 1 当【红】、2 当【黄】(环境没准备好不算缺陷);
    ⑤ 本判据自己必须登记进 ctest —— 【不然它也是一句文档】。

  ★ 另有两条"不许漏掉" ★
    · 文件名长得像裁判(indep_check / contract_check / judge)却【没写声明】的脚本
      ⇒ 红(看着像裁判、实际没人知道它是不是、也没人调用它);
    · 一个裁判都没找到 ⇒ 红("我什么都没看" ≠ "没问题")。

用法
----
    python scripts/check_judge_registry.py
    python scripts/check_judge_registry.py --root <另一个仓库根>(自测用)
退出码:0 全过 / 1 有登记问题 / 2 环境没准备好(仓库结构不对)
"""
import argparse
import re
import sys
from pathlib import Path

SCRIPTS = Path(__file__).resolve().parent
ROOT = SCRIPTS.parent

RUNNER_NAME = "run_independent_judges.ps1"
WORKFLOW_REL = ("", ".github", "workflows", "build.yml")
CMAKE_REL = ("", "hmi", "tests", "CMakeLists.txt")

# 声明行的形状(机器可读 —— 判定一律走 ASCII)
# ★ 行首允许有空白:workflow 里那行是 YAML 注释,缩进在它前面。
#   (2026-11-17 实测踩到:第一版写成 ^#\s*JUDGE-CI ⇒ 明明写对了却报红。
#    教训跟"本地绿 ≠ CI 绿"同族:【尺子】自己错了,得先怀疑尺子。)
DECL = re.compile(r"^[ \t]*#\s*JUDGE:\s*(\S+)\s*$", re.MULTILINE)
CLI = re.compile(r"^[ \t]*#\s*JUDGE-CLI:\s*(.*)$", re.MULTILINE)
EXIT = re.compile(r"^[ \t]*#\s*JUDGE-EXIT:\s*(.*)$", re.MULTILINE)
RUNNER_EXIT = re.compile(r"^[ \t]*#\s*JUDGE-RUNNER-EXIT:\s*(.*)$", re.MULTILINE)
CI_CONTRACT = re.compile(r"^[ \t]*#\s*JUDGE-CI:\s*(.*)$", re.MULTILINE)

# 声明必须出现在文件头这么多行之内(裁判文件的导语可能很长)
HEADER_LINES = 40

# "长得像裁判"的文件名 —— 命中就必须写声明
JUDGE_SHAPED = (
    re.compile(r"_indep_check\.py$"),
    re.compile(r"_contract_check\.py$"),
    re.compile(r"_judge.*\.py$"),
    re.compile(r"^judge_.*\.py$"),
)

EXPECTED_EXIT_MAP = ("0=pass", "1=defect", "2=env-not-ready")

fails = []


def check(label: str, cond: bool, detail: str = "") -> None:
    print("  %s %s %s" % ("OK  " if cond else "FAIL", label, detail))
    if not cond:
        fails.append(label)


def read_head(text: str, n: int = HEADER_LINES) -> str:
    return "\n".join(text.splitlines()[:n])


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", default="",
                    help="仓库根(留空 = 本脚本所在的仓库)")
    args = ap.parse_args()

    root = Path(args.root).resolve() if args.root else ROOT
    scripts = root / "scripts"
    runner = scripts / RUNNER_NAME
    workflow = root.joinpath(*WORKFLOW_REL)
    cmake = root.joinpath(*CMAKE_REL)

    if not scripts.is_dir():
        print("★ 找不到 scripts/ 目录:%s" % scripts)
        print("RESULT: FAIL —— 环境没准备好(仓库结构不对)")
        return 2

    # =====================================================================
    # ① 发现裁判 —— 文件头写了 "# JUDGE:" 的 .py
    # =====================================================================
    self_name = Path(__file__).name
    judges = {}          # 文件名 -> 文件头
    undeclared = []      # 长得像裁判、却没写声明的
    for p in sorted(scripts.glob("*.py")):
        if p.name == self_name:
            continue          # 本判据自己不是"独立裁判"
        if p.name.startswith("negctl_"):
            # ★ negctl_* 是【负向对照】那一族(由 check_negctl_registry.py 管),
            #   不是独立裁判 —— 名字撞了而已,别把它算进来。
            #   (不加这一条,scripts/negctl_judge_registry.py 会被当成
            #    "看着像裁判却没声明" ⇒ 连阳性对照都会红。)
            continue
        text = p.read_text(encoding="utf-8", errors="replace")
        head = read_head(text)
        m = DECL.search(head)
        if m:
            judges[p.name] = head
            continue
        if any(rx.search(p.name) for rx in JUDGE_SHAPED):
            undeclared.append(p.name)

    print("=== scripts/ 里声明过的独立裁判:%d 个 ===" % len(judges))
    for n in judges:
        print("  %s" % n)
    print()
    print("=== 长得像裁判、却没写 '# JUDGE:' 声明的:%d 个 ===" % len(undeclared))
    for n in undeclared:
        print("  %s" % n)

    check("至少找到一个独立裁判", len(judges) > 0,
          "(一个都没有 ⇒ 这条判据什么也没查)")
    check("没有【看着像裁判却没声明】的脚本", len(undeclared) == 0,
          "(既没人知道它是不是裁判,也没人调用它 ⇒ 既不跑也不说)")

    # =====================================================================
    # ② 每个裁判:声明齐不齐
    # =====================================================================
    print()
    print("=== 逐个核裁判的声明 ===")
    for n, head in judges.items():
        mc = CLI.search(head)
        cli = mc.group(1) if mc else ""
        check("%s 声明了 JUDGE-CLI" % n, bool(cli),
              "(声明: %s)" % (cli or "★缺 —— 别人不知道怎么调它"))
        check("%s 声明了 --exe" % n, "--exe" in cli)
        check("%s 声明了 --pkg-dir" % n, "--pkg-dir" in cli)

        me = EXIT.search(head)
        ex = me.group(1) if me else ""
        check("%s 声明了 JUDGE-EXIT" % n, bool(ex),
              "(声明: %s)" % (ex or "★缺 —— 别人不知道退出码什么意思"))
        for token in EXPECTED_EXIT_MAP:
            check("%s 的 JUDGE-EXIT 含 %s" % (n, token), token in ex)

    # =====================================================================
    # ③ runner —— 它必须存在、必须调用每一个裁判、必须说清退出码
    # =====================================================================
    print()
    print("=== 核 runner ===")
    check("runner 存在:%s" % RUNNER_NAME, runner.is_file(),
          "(路径:%s)" % runner)
    rtext = runner.read_text(encoding="utf-8", errors="replace") if runner.is_file() else ""
    for n in judges:
        check("runner 调用了 %s" % n, n in rtext,
              "(没被调用 ⇒ 这个裁判永远不跑)")
    check("runner 传了 --pkg-dir", "--pkg-dir" in rtext)
    check("runner 传了 --exe", "--exe" in rtext)

    mre = RUNNER_EXIT.search(rtext)
    rex = mre.group(1) if mre else ""
    check("runner 声明了 JUDGE-RUNNER-EXIT", bool(rex),
          "(声明: %s)" % (rex or "★缺"))
    for token in EXPECTED_EXIT_MAP:
        check("runner 的 JUDGE-RUNNER-EXIT 含 %s" % token, token in rex)
    check("runner 有【退 1】的分支", ("Die 1 " in rtext) or ("exit 1" in rtext),
          "(退出码 1 = 判据没过 = 缺陷)")
    check("runner 有【退 2】的分支", ("Die 2 " in rtext) or ("exit 2" in rtext),
          "(退出码 2 = 环境没准备好 = 不算缺陷)")

    # =====================================================================
    # ④ workflow —— runner 必须真的在流水线里跑,且区分红/黄
    # =====================================================================
    print()
    print("=== 核 CI workflow ===")
    check("workflow 存在", workflow.is_file(), "(路径:%s)" % workflow)
    wtext = workflow.read_text(encoding="utf-8", errors="replace") if workflow.is_file() else ""
    check("workflow 调用了 runner", RUNNER_NAME in wtext,
          "(没在流水线里跑 ⇒ 独立裁判只在文档里)")
    mci = CI_CONTRACT.search(wtext)
    cidecl = mci.group(1) if mci else ""
    check("workflow 声明了 JUDGE-CI", bool(cidecl),
          "(声明: %s)" % (cidecl or "★缺"))
    check("workflow 的 JUDGE-CI 说 1=red", "1=red" in cidecl)
    check("workflow 的 JUDGE-CI 说 2=warn", "2=warn" in cidecl)
    check("workflow 用了 ::warning::", "::warning::" in wtext,
          "(退出码 2 = 环境没准备好 ⇒ 只能是黄,不能是红)")

    # =====================================================================
    # ⑤ 本判据自己必须登记进 ctest —— 【不然它也是一句文档】
    # =====================================================================
    print()
    print("=== 核本判据自己的登记状态 ===")
    ctext = cmake.read_text(encoding="utf-8", errors="replace") if cmake.is_file() else ""
    check("CMakeLists.txt 存在", bool(ctext), "(路径:%s)" % cmake)
    check("本判据已登记进 ctest", "check_judge_registry.py" in ctext,
          "(没登记 ⇒ 这条判据在流水线上一次都没跑过)")
    check("登记名是 tst_JudgeRegistry", "tst_JudgeRegistry" in ctext)

    print()
    if not fails:
        print("RESULT: PASS —— 每个独立裁判都被 runner 调用、runner 在 CI 里跑、"
              "退出码 1 当红 2 当黄,没有【既不跑也不说】的")
        return 0
    print("RESULT: FAIL -> %s" % fails)
    return 1


if __name__ == "__main__":
    sys.exit(main())
