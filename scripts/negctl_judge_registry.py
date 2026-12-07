#!/usr/bin/env python3
# -*- coding: utf-8 -*-
# NEGCTL: manual — 它要临时复制一份"假仓库"再改坏它,临时目录会落在 TEMP 里;
#          仓库本身一个字节都不动(所以它其实可以在 CI 里跑,见 hmi/tests/CMakeLists.txt
#          里的 tst_JudgeRegistryNegCtl)—— 保留这个声明是为了说明它为什么【不碰工作区】。
"""阶段 G 收口后(G-42)负向对照:把"独立裁判的登记状态"这条判据拆掉,断言它【变红】。

★ 为什么需要这个脚本 ★
  ----------------------------------------------------------
  仓库里最贵的一条纪律:**把守卫拆掉,判据必须变红;不红先怀疑尺子再怀疑 bug。**

  G-42 加了一条判据 `scripts/check_judge_registry.py`(ctest 目标 `tst_JudgeRegistry`),
  守的是"独立裁判不会腐烂":

    ① 裁判脚本要写机器可读的声明(`# JUDGE:` / `# JUDGE-CLI:` / `# JUDGE-EXIT:`);
    ② 声明过的裁判必须被 `scripts/run_independent_judges.ps1` 调用;
    ③ runner 必须被 `.github/workflows/build.yml` 调用;
    ④ workflow 必须把退出码 1 当【红】、2 当【黄】;
    ⑤ 这条判据自己必须登记进 ctest(不然它也是一句文档);
    ⑥ 文件名长得像裁判却没写声明的脚本 ⇒ 红;
    ⑦ 一个裁判都没找到 ⇒ 红("我什么都没看" ≠ "没问题")。

  这些"规矩"全是**文本约定** —— 约定最擅长的事就是:
  【文档上写着有人管,实际上没人管】。
  所以这条判据自己必须先被咬一次。

★ 怎么咬 ★
  这条判据自带 `--root` 参数(为了能自测)⇒ 负向对照拿一份【临时副本】当仓库,
  在副本上拆守卫 ⇒ **工作区一个字节都不动**(不像别的 negctl 要改 C++ 源码再重编)。

  五组变异,每组只拆一处,期望【恰好】红在预期的那一条上:

    M1  runner 里去掉一个裁判的引用     ⇒ 红:"runner 调用了 openapi_contract_check.py"
    M2  workflow 里去掉 runner 的调用   ⇒ 红:"workflow 调用了 runner"
    M3  workflow 里去掉 `# JUDGE-CI`    ⇒ 红:"workflow 声明了 JUDGE-CI"
    M4  新加一个没写声明的"裁判状"脚本 ⇒ 红:"没有【看着像裁判却没声明】的脚本"
    M5  去掉本判据自己的 ctest 登记     ⇒ 红:"本判据已登记进 ctest"

  另有一条【阳性对照】:原样的副本必须是**绿的** ——
  否则就是尺子坏了,后面全都不能信。

用法
----
    python -X utf8 -I scripts/negctl_judge_registry.py
退出码:0 = 五组变异全部按预期变红(尺子是好的) / 1 = 有变异没变红
"""
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CHECKER = ROOT / "scripts" / "check_judge_registry.py"
PY = sys.executable


def make_copy(tmp: Path) -> Path:
    """复制出判据要看的那些东西,当一份"假仓库"。"""
    root = tmp / "repo"
    # ① scripts/ 整个(判据要在这里面发现裁判)
    shutil.copytree(ROOT / "scripts", root / "scripts",
                    ignore=shutil.ignore_patterns("__pycache__", "*.pyc"))
    # ② workflow
    wf_dir = root / ".github" / "workflows"
    wf_dir.mkdir(parents=True, exist_ok=True)
    shutil.copy2(ROOT / ".github" / "workflows" / "build.yml", wf_dir / "build.yml")
    # ③ CMakeLists(判据要看本判据自己的登记状态)—— 只要这一个文件,不用整棵 hmi/
    cm_dir = root / "hmi" / "tests"
    cm_dir.mkdir(parents=True, exist_ok=True)
    shutil.copy2(ROOT / "hmi" / "tests" / "CMakeLists.txt", cm_dir / "CMakeLists.txt")
    return root


def run_judge(root: Path):
    p = subprocess.run(
        [PY, "-X", "utf8", "-I", str(CHECKER), "--root", str(root)],
        capture_output=True, text=True, encoding="utf-8", errors="replace")
    return p.returncode, (p.stdout or "") + (p.stderr or "")


def expect_red(name: str, rc: int, out: str, must_contain: str) -> bool:
    if rc != 1:
        print("  ★ %s:判据没有判红(退出码 %d)—— 尺子坏了" % (name, rc))
        return False
    if must_contain not in out:
        print("  ★ %s:红了,但红在别的地方(期望含:%s)" % (name, must_contain))
        for line in out.splitlines():
            if "FAIL" in line:
                print("     ", line)
        return False
    print("  OK   %s:变红,且红在预期的那一条上(%s)" % (name, must_contain))
    return True


def main() -> int:
    ok = True

    # ---------- 阳性对照:原样的副本必须绿 ----------
    print("=== 阳性对照:原样的副本 ===")
    with tempfile.TemporaryDirectory(prefix="g42_negctl_") as td:
        root = make_copy(Path(td))
        rc, out = run_judge(root)
        print("  退出码 = %d" % rc)
        if rc != 0:
            print("  ★ 阳性对照就红了 —— 尺子有问题,后面全都不能信")
            for line in out.splitlines():
                if "FAIL" in line:
                    print("     ", line)
            ok = False
        else:
            print("  OK   原样的副本是绿的(尺子是好的)")

    # ---------- M1 ----------
    print()
    print("=== M1:runner 里去掉 openapi_contract_check.py 的引用 ===")
    with tempfile.TemporaryDirectory(prefix="g42_negctl_") as td:
        root = make_copy(Path(td))
        p = root / "scripts" / "run_independent_judges.ps1"
        raw = p.read_bytes()
        t = raw.decode("utf-8-sig")
        t2 = t.replace("openapi_contract_check.py", "openapi_contract_check_DISABLED.py")
        if t2 == t:
            print("  ★ 没改成 —— 负向对照没生效")
            ok = False
        else:
            p.write_bytes(b"\xef\xbb\xbf"
                          + t2.replace("\r\n", "\n").encode("utf-8")
                          .replace(b"\n", b"\r\n"))
            rc, out = run_judge(root)
            print("  退出码 = %d" % rc)
            ok &= expect_red("M1", rc, out, "runner 调用了 openapi_contract_check.py")

    # ---------- M2 ----------
    print()
    print("=== M2:workflow 里去掉 runner 的调用 ===")
    with tempfile.TemporaryDirectory(prefix="g42_negctl_") as td:
        root = make_copy(Path(td))
        p = root / ".github" / "workflows" / "build.yml"
        t = p.read_text(encoding="utf-8")
        t2 = t.replace("run_independent_judges.ps1", "judges_DISABLED.ps1")
        if t2 == t:
            print("  ★ 没改成 —— 负向对照没生效")
            ok = False
        else:
            p.write_text(t2, encoding="utf-8", newline="")
            rc, out = run_judge(root)
            print("  退出码 = %d" % rc)
            ok &= expect_red("M2", rc, out, "workflow 调用了 runner")

    # ---------- M3 ----------
    print()
    print("=== M3:workflow 里去掉 JUDGE-CI 声明 ===")
    with tempfile.TemporaryDirectory(prefix="g42_negctl_") as td:
        root = make_copy(Path(td))
        p = root / ".github" / "workflows" / "build.yml"
        t = p.read_text(encoding="utf-8")
        t2 = t.replace("# JUDGE-CI: 1=red 2=warn", "# (契约被删掉了)")
        if t2 == t:
            print("  ★ 没改成 —— 负向对照没生效")
            ok = False
        else:
            p.write_text(t2, encoding="utf-8", newline="")
            rc, out = run_judge(root)
            print("  退出码 = %d" % rc)
            ok &= expect_red("M3", rc, out, "workflow 声明了 JUDGE-CI")

    # ---------- M4 ----------
    print()
    print("=== M4:新加一个没写声明的裁判状脚本 ===")
    with tempfile.TemporaryDirectory(prefix="g42_negctl_") as td:
        root = make_copy(Path(td))
        (root / "scripts" / "brand_new_indep_check.py").write_text(
            "#!/usr/bin/env python3\n# 我忘了写 JUDGE 声明\nprint('hi')\n",
            encoding="utf-8")
        rc, out = run_judge(root)
        print("  退出码 = %d" % rc)
        ok &= expect_red("M4", rc, out, "没有【看着像裁判却没声明】的脚本")

    # ---------- M5 ----------
    print()
    print("=== M5:去掉本判据自己的 ctest 登记 ===")
    with tempfile.TemporaryDirectory(prefix="g42_negctl_") as td:
        root = make_copy(Path(td))
        p = root / "hmi" / "tests" / "CMakeLists.txt"
        t = p.read_text(encoding="utf-8")
        t2 = t.replace("check_judge_registry.py", "judge_registry_DISABLED.py")
        if t2 == t:
            print("  ★ 没改成 —— 负向对照没生效")
            ok = False
        else:
            p.write_text(t2, encoding="utf-8", newline="")
            rc, out = run_judge(root)
            print("  退出码 = %d" % rc)
            ok &= expect_red("M5", rc, out, "本判据已登记进 ctest")

    print()
    print("RESULT: " + ("PASS —— 五组负向对照全部按预期变红(尺子是好的)"
                       if ok else "FAIL —— 有负向对照没变红"))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
