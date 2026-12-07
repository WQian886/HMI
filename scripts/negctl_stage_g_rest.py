# -*- coding: utf-8 -*-
# NEGCTL: manual — 它要临时改 C++ 源码再重编,在 ctest 里跑会动工作区,跟并行跑的目标打架
"""阶段 G(2026-11-13)负向对照:把 REST 层的判据逐个改坏,ctest 【必须判红】。

★ 为什么需要这个脚本 ★
  ----------------------------------------------------------
  阶段 G 一次加了九个判据文件(写闸 / token 表 / 鉴权 / 查询解析 / DTO /
  业务层 / 端到端 / OpenAPI 文档)。判据写得多不等于判据【咬得住】——
  一条从没红过的测试只能证明"现在是这样",不能证明"它会抓"。
  判据和实现"同时错"的时候,正向测试照样是绿的。

  ★ 本项目最贵的一条纪律:把守卫拆掉,判据必须变红;不红先怀疑尺子再怀疑 bug ★

  这个脚本把十处守卫各拆一次,看 ctest 会不会响:

    M1(写闸·公共层)去掉权限闸
            ⇒ tst_VariableWriteRequest 必须【红】
              (viewer_hasNoPermission / readOnly_beatsNoPermission)
              ★ 这条最要命:它对应现场那个症状 —— "没权限的人也能远程写 PLC"。

    M2(鉴权·公共层)被禁用的用户照样放行
            ⇒ tst_RestAuth 必须【红】
              (auth_userDisabled_isRejected / auth_disabledUser_isForbiddenNotUnauthorized)
              ★ 同样要命:"禁用用户"这个功能对远程写通道形同虚设。

    M3(token 表)吊销不生效
            ⇒ tst_ApiTokenStore 必须【红】
              (find_revoked_isRevoked / find_revokedBeatsExpired)

    M4(查询解析)没给 area 也当成"给了空的"
            ⇒ tst_RestQuery 必须【红】
              (emptyQuery_areaIsNull / area_emptyButPresent_meansUnassignedOnly)
              ★ 拿筛选器制造一次静默失败:"筛未分配"退化成"不筛"。

    M5(查询解析)13 位毫秒时间戳当成秒
            ⇒ tst_RestQuery 必须【红】
              (timestamp_secondsAndMillis_meanTheSameMoment)
              ★ 把毫秒当秒,时间落在 55000 年,查出来永远是空,
                而接口回 200 + 空数组 —— 看着像"这段时间没有报警"。

    M6(业务层)报警历史不倒序
            ⇒ tst_RestApi 必须【红】
              (listAlarms_newestFirst / listAlarms_limitTakesTheNewest)

    M7(接线层)不认识的路径回 200 而不是 404
            ⇒ tst_RestServer 必须【红】
              (get_unknownPath_is404Json)

    M8(文档层)文档里的路径跟真实路由对不上
            ⇒ tst_OpenApiDoc 必须【红】
              (doc_paths_matchTheServerRoutes)
              ★ 这条守的是"文档骗人":文档里有、路由里没有 ⇒
                客户端照文档调,拿到 404,而服务端日志一片安静。

    M9(文档层)响应的 schema 被直接塞在媒体类型那一层
            ⇒ tst_OpenApiDoc 必须【红】
              (doc_responseMediaTypeObjectsHaveSchema)
              ★ 这条守的是"文档不是合法的 OpenAPI 3.0":G-41(2026-11-17)里
                独立的校验器就是这么抓到整份文档不合法的 ——
                而在补上这条判据之前,文档"内容写得很全但形态是错的"完全可以全绿。

    M10(文档层)/api/v1/docs 的媒体类型写成 application/json
            ⇒ tst_OpenApiDoc 必须【红】
              (doc_mediaTypes_matchTheServerRoutes)
              ★ 这条守的是"文档写的媒体类型和服务器真回的不一样":
                客户端按文档写好解析逻辑,到了那个端点上炸,而别的端点全对。

  判据红的唯一依据是【ctest 的退出码】——不是本脚本自己的判断。
  ★ 而且每次变异之后都要【重编】——
    只改源码不重编,跑的还是上轮的二进制,那就是一条会骗人的假绿。
    (本仓库第 6 次栽在"跑的是旧二进制"上;见 memory:hmi-restore-file-mtime-trap。)

用法:
    python -X utf8 -I scripts/negctl_stage_g_rest.py

退出码:
    0 = 基线绿、十组变异全红、还原后绿、还原逐字节一致
    1 = 任一环节不符合预期
"""

import io
import os
import shutil
import subprocess
import sys
import tempfile
import time

# ---- 路径:全部从本文件位置推出来,不写死 ----------------------------------
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "hmi", "src")
TEST_BUILD_DIR = os.path.join(ROOT, "hmi", "tests", "build_ninja")

WRITE_REQ_CPP = os.path.join(SRC, "plc", "VariableWriteRequest.cpp")
REST_AUTH_CPP = os.path.join(SRC, "rest", "RestAuth.cpp")
TOKEN_STORE_CPP = os.path.join(SRC, "auth", "ApiTokenStore.cpp")
REST_QUERY_CPP = os.path.join(SRC, "rest", "RestQuery.cpp")
REST_API_CPP = os.path.join(SRC, "rest", "RestApi.cpp")
REST_SERVER_CPP = os.path.join(SRC, "rest", "RestServer.cpp")
OPENAPI_CPP = os.path.join(SRC, "rest", "OpenApiDoc.cpp")


def sha256_of(path):
    import hashlib
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()


# ---- 工具链:从【这个构建目录自己的 cache】里读 ------------------------------
# ★ 为什么不用"猜"一个 cmake ★
#   本机有两套 cmake(D:\Qt\Tools\CMake_64 与 VS 自带)。
#   用错一套去编一个【别的 cmake 配置出来的】构建目录,
#   轻则报"cache 是别的版本生成的",重则悄悄改了配置。
#   ⇒ 问 build_ninja/CMakeCache.txt 自己 —— 它记着当初是谁配置的。
def read_cache():
    cache = {}
    path = os.path.join(TEST_BUILD_DIR, "CMakeCache.txt")
    with io.open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            line = line.strip()
            if not line or line.startswith(("#", "//")) or "=" not in line:
                continue
            k, v = line.split("=", 1)
            cache[k] = v
    return cache


def find_cmake():
    cache = read_cache()
    c = cache.get("CMAKE_COMMAND")
    if c and os.path.isfile(c):
        return c
    for cand in (r"D:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE"
                 r"\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe",
                 r"D:\Qt\Tools\CMake_64\bin\cmake.exe"):
        if os.path.isfile(cand):
            return cand
    from shutil import which
    return which("cmake")


def find_qt_bin():
    """Qt 的 bin 目录(运行测试要 DLL 在 PATH 上;编译要 moc)。"""
    cache = read_cache()
    qt6 = cache.get("Qt6_DIR", "")
    if qt6:
        # .../lib/cmake/Qt6  ⇒ 往上三层是 Qt 根
        root = qt6
        for _ in range(3):
            root = os.path.dirname(root)
        cand = os.path.join(root, "bin")
        if os.path.isdir(cand):
            return cand
    for cand in (r"D:\Qt\6.8.3\msvc2022_64\bin",):
        if os.path.isdir(cand):
            return cand
    return None


def find_vcvars():
    """找 vcvars64.bat。先用 vswhere(问 VS 装在哪),找不到再退到常见固定路径。"""
    vswhere = os.path.join(
        os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"),
        "Microsoft Visual Studio", "Installer", "vswhere.exe")
    if os.path.isfile(vswhere):
        try:
            r = subprocess.run(
                [vswhere, "-latest", "-products", "*",
                 "-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64",
                 "-property", "installationPath"],
                capture_output=True, text=True, errors="replace")
            inst = r.stdout.strip()
            if inst:
                cand = os.path.join(inst, "VC", "Auxiliary", "Build", "vcvars64.bat")
                if os.path.isfile(cand):
                    return cand
        except Exception:
            pass
    for cand in (
            r"D:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat",
            r"C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"):
        if os.path.isfile(cand):
            return cand
    return None


def read_text(path):
    # ★ newline="" —— 不让 Python 自己做换行转换,
    #   否则写回去的时候整个文件的换行符会被改一遍(CRLF → LF),
    #   还原就【不彻底】了。
    with io.open(path, encoding="utf-8", newline="") as f:
        return f.read()


def write_text(path, text):
    """写回源文件。带重试 —— 杀毒软件的实时扫描会在刚改过的文件上
    短暂持有句柄,那个窗口里写会抛 PermissionError。"""
    last = None
    for attempt in range(12):
        try:
            with io.open(path, "w", encoding="utf-8", newline="") as f:
                f.write(text)
            return
        except PermissionError as e:
            last = e
            time.sleep(0.5)
    raise RuntimeError("写 %s 失败:%s" % (path, last))


def mutate(path, old, new):
    """把 old 换成 new。old 必须【恰好出现一次】—— 出现 0 次说明源码结构变了
    (脚本在闹,不是变异生效);出现多次说明我挑的片段不够唯一,会误伤别处。"""
    original = read_text(path)
    n = original.count(old)
    if n != 1:
        print("!! 片段出现 %d 次(要求恰好 1 次):%s" % (n, old))
        return False
    write_text(path, original.replace(old, new, 1))
    return True


def build_targets(vcvars, cmake, targets):
    """重编被测测试。返回 (ok, 输出)。

    ★ 必须【重编】才能验变异:只改源码不重编,跑的还是上轮的二进制。
    """
    qtbin = find_qt_bin() or ""
    batfile = os.path.join(tempfile.gettempdir(), "negctl_stage_g_rest_build.bat")
    with io.open(batfile, "w", encoding="ascii", newline="\r\n") as f:
        f.write("@echo off\r\n")
        f.write('call "%s" >nul 2>&1\r\n' % vcvars)
        # ★ Windows SDK 在 D: 而 vcvars64 找不到它(reg.exe 在沙箱里被挡),
        #   所以手工补上 include/lib 路径 —— 否则 cl.exe 找不到 windows.h。
        f.write("set SDK=D:\\Windows Kits\\10\r\n")
        f.write("set SDKVER=10.0.22621.0\r\n")
        f.write("set PATH=%SDK%\\bin\\%SDKVER%\\x64;%PATH%\r\n")
        f.write("set INCLUDE=%SDK%\\Include\\%SDKVER%\\um;%SDK%\\Include\\%SDKVER%\\shared;"
                "%SDK%\\Include\\%SDKVER%\\ucrt;%SDK%\\Include\\%SDKVER%\\winrt;%INCLUDE%\r\n")
        f.write("set LIB=%SDK%\\Lib\\%SDKVER%\\um\\x64;%SDK%\\Lib\\%SDKVER%\\ucrt\\x64;%LIB%\r\n")
        if qtbin:
            f.write("set PATH=%s;%%PATH%%\r\n" % qtbin)
        f.write('cd /d "%s"\r\n' % TEST_BUILD_DIR)
        f.write('"%s" --build . --target %s\r\n' % (cmake, " ".join(targets)))
        f.write("exit /b %ERRORLEVEL%\r\n")
    r = subprocess.run(["cmd", "/c", batfile], cwd=ROOT,
                       capture_output=True, text=True, errors="replace")
    return (r.returncode == 0), (r.stdout + r.stderr)[-3000:]


def run_tests(names):
    """跑一次被测测试。返回 (是否通过, ctest 输出)。

    ★ 判据是【ctest 的退出码】,不是本脚本对输出的解读 ——
      "看输出像不像红了"是本项目反复吃过的那种自欺。
    ★ 而且必须确认 ctest 【真的跑了这些目标】——
      `ctest -R 名字` 在名字不存在时也会返回 0 并打印
      "No tests were found!!!" ⇒ 那是一条会骗人的假绿(2026-11-10 实测过)。
    """
    ctest = os.path.join(os.path.dirname(find_cmake() or ""), "ctest.exe")
    env = dict(os.environ)
    env["QT_QPA_PLATFORM"] = "offscreen"
    r = subprocess.run(
        [ctest, "-R", "^(" + "|".join(names) + ")$", "--output-on-failure"],
        cwd=TEST_BUILD_DIR, capture_output=True, text=True,
        errors="replace", env=env)
    out = (r.stdout or "") + (r.stderr or "")
    ran = all(n in out for n in names) and ("No tests were found" not in out)
    if not ran:
        print("  ★ ctest 压根没跑这些目标(名字对不上?)—— 这次结果不算数 ★")
        print(out[-1500:])
        return False, out
    return (r.returncode == 0), out


def restore(path, backup):
    """还原源文件。

    ★ 必须 shutil.copy 而不是 copy2:copy2 会把【备份的 mtime】一起带回来,
      而备份是从改之前的文件拷的 —— mtime 变旧,ninja 判定"不用重编",
      于是还原后跑的还是被变异的二进制。
      (见 memory:hmi-restore-file-mtime-trap。)
    """
    last = None
    for attempt in range(12):
        try:
            shutil.copy(backup, path)
            now = os.stat(path).st_mtime
            os.utime(path, (now + 1, now + 1))
            return True
        except PermissionError as e:
            last = e
            time.sleep(0.5)
    raise RuntimeError(
        "还原 %s 失败(重试 12 次仍是 PermissionError:%s)。"
        "备份还在:%s —— 请手动 copy 回去。" % (path, last, backup))


# ---- 八组变异 --------------------------------------------------------------
# 每组 = (名字, 源文件, 旧片段, 新片段, 受影响的测试)
MUTATIONS = [
    ("M1(写闸·公共层) 去掉权限闸",
     WRITE_REQ_CPP,
     "if (!qwhmi::auth::checkPermission(role, qwhmi::auth::Permission::WriteVariable)) {",
     "if (false) {   // ★ 变异:去掉权限闸",
     ["tst_VariableWriteRequest"]),

    ("M2(鉴权·公共层) 被禁用的用户照样放行",
     REST_AUTH_CPP,
     "if (u->disabled) {",
     "if (false) {   // ★ 变异:禁用用户也能过",
     ["tst_RestAuth"]),

    ("M3(token 表) 吊销不生效",
     TOKEN_STORE_CPP,
     "if (t.revoked) {",
     "if (false) {   // ★ 变异:吊销不生效",
     ["tst_ApiTokenStore"]),

    ("M4(查询解析) 没给 area 也当成'给了空的'",
     REST_QUERY_CPP,
     'if (q.hasQueryItem(QStringLiteral("area"))) {',
     'if (true) {   // ★ 变异:没给 area 也当"给了空的"',
     ["tst_RestQuery"]),

    ("M5(查询解析) 13 位毫秒时间戳当成秒",
     REST_QUERY_CPP,
     "if (t.size() == 13)      { *outMs = n; return true; }",
     "if (t.size() == 13)      { *outMs = n * 1000; return true; }   // ★ 变异:毫秒当秒",
     ["tst_RestQuery"]),

    ("M6(业务层) 报警历史不倒序",
     REST_API_CPP,
     "for (int i = n - 1; i >= 0 && arr.size() < take; --i) {",
     "for (int i = 0; i < n && arr.size() < take; ++i) {   // ★ 变异:不倒序",
     ["tst_RestApi"]),

    ("M7(接线层) 不认识的路径回 200 而不是 404",
     REST_SERVER_CPP,
     "QHttpServerResponder::StatusCode::NotFound);",
     "QHttpServerResponder::StatusCode::Ok);   // ★ 变异:404 变 200",
     ["tst_RestServer"]),

    ("M8(文档层) 文档路径跟真实路由对不上",
     OPENAPI_CPP,
     'addPath(paths, QStringLiteral("/api/v1/openapi.json"), op);',
     'addPath(paths, QStringLiteral("/api/v1/openapi-json"), op);   // ★ 变异:路径漂了',
     ["tst_OpenApiDoc"]),

    ("M9(文档层) 响应的 schema 被直接塞在媒体类型那一层",
     OPENAPI_CPP,
     "    QJsonObject mediaObj;\n"
     "    mediaObj.insert(QStringLiteral(\"schema\"), schema);",
     "    QJsonObject mediaObj;\n"
     "    mediaObj = schema;   // ★ 变异:schema 直接塞在媒体类型那一层",
     ["tst_OpenApiDoc"]),

    ("M10(文档层) /api/v1/docs 的媒体类型写成 application/json",
     OPENAPI_CPP,
     'respEntryMedia(QStringLiteral("text/html"),',
     'respEntryMedia(QStringLiteral("application/json"),   // ★ 变异:媒体类型对不上',
     ["tst_OpenApiDoc"]),
]


def main():
    watched = sorted({m[1] for m in MUTATIONS})
    for f in watched:
        if not os.path.isfile(f):
            print("找不到文件: " + f)
            return 1
    if not os.path.isdir(TEST_BUILD_DIR):
        print("找不到测试构建目录: " + TEST_BUILD_DIR + "(先编一次)")
        return 1
    vcvars = find_vcvars()
    cmake = find_cmake()
    if not vcvars or not cmake:
        print("找不到 vcvars64.bat / cmake.exe")
        return 1
    print("cmake = " + cmake)
    print("vcvars= " + vcvars)

    sha_before = {p: sha256_of(p) for p in watched}
    baks = {p: p + ".negctl.bak" for p in watched}
    for p in watched:
        shutil.copy(p, baks[p])

    results = {}

    def restore_all():
        for p in watched:
            if os.path.isfile(baks[p]):
                restore(p, baks[p])

    try:
        # ---- ① 基线 ----------------------------------------------------
        print("=== ① 基线(修好的代码)===")
        all_targets = []
        for m in MUTATIONS:
            for t in m[4]:
                if t not in all_targets:
                    all_targets.append(t)
        ok, out = build_targets(vcvars, cmake, all_targets)
        if not ok:
            print("基线编译失败:\n", out)
            return 1
        green, out = run_tests(all_targets)
        print("  ctest 通过=%s" % green)
        if not green:
            print("!! 基线就不绿 —— 这一轮什么也验不了(先修基线)")
            print(out[-2000:])
            return 1
        results["baseline_green"] = True

        # ---- ②~⑪ 十组变异 -----------------------------------------------
        for i, (name, path, old, new, targets) in enumerate(MUTATIONS, start=2):
            print("\n=== %s %s ===" % (chr(0x2460 + i - 2), name))
            if not mutate(path, old, new):
                print("!! 找那一行失败(源文件结构变了?)")
                restore_all()
                return 1
            ok, out = build_targets(vcvars, cmake, targets)
            if not ok:
                print("  变异后编译失败(编译不过也算红):\n", out[-1500:])
                results["m%d_red" % (i - 1)] = True
            else:
                green, out = run_tests(targets)
                print("  ctest 通过=%s" % green)
                results["m%d_red" % (i - 1)] = (not green)
                if green:
                    print("★ 变异后【仍然全绿】—— 判据没咬住 ★")
            restore_all()

        # ---- ⑩ 还原后再跑一次 ---------------------------------------------
        print("\n=== ⑩ 还原后重跑 ===")
        ok, out = build_targets(vcvars, cmake, all_targets)
        if not ok:
            print("还原后编译失败:\n", out)
            return 1
        green, out = run_tests(all_targets)
        print("  ctest 通过=%s" % green)
        results["restored_green"] = green
    finally:
        # 无论如何都要还原源文件。
        # ★ 这里【不能】抛异常把备份吞掉:还原失败时必须让备份留在原地并大声报出来。
        for p in watched:
            if not os.path.isfile(baks[p]):
                continue
            try:
                restore(p, baks[p])
                os.remove(baks[p])
                print("已还原 " + p)
            except Exception as e:
                print("★★ 还原 %s 失败:%s" % (p, e))
                print("★★ 备份留在原地:%s" % baks[p])
                print("★★ 请手动 copy 回去,别让它停在变异状态。")
                results["restore_identical"] = False
                return 1
        print("\n已还原源文件")

    # ---- 还原必须【逐字节】一致 ------------------------------------------
    for path, sha in sha_before.items():
        now = sha256_of(path)
        if now != sha:
            print("★ 还原后文件内容不一致:%s" % path)
            print("  跑前 %s" % sha)
            print("  跑后 %s" % now)
            results["restore_identical"] = False
            break
    else:
        results["restore_identical"] = True
        print("★ 还原后所有源文件逐字节一致(SHA256 对得上)")

    need = ["baseline_green", "restored_green", "restore_identical"]
    need += ["m%d_red" % (i + 1) for i in range(len(MUTATIONS))]
    if all(results.get(k) for k in need):
        print("\n★ 结论:基线绿、十组变异全红、还原后绿、还原逐字节一致 —— "
              "阶段 G 那批判据确实咬得住 ★")
        return 0
    print("\n★ 结论:不符合预期 ★")
    for k in need:
        print("  %-16s %s" % (k, results.get(k)))
    return 1


if __name__ == "__main__":
    sys.exit(main())
