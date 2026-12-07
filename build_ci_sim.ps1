# build_ci_sim.ps1 -- 【照抄 CI 的命令】在本机从零构建一次(2026-11-16 加)
#
# 用法:
#   powershell -ExecutionPolicy Bypass -File .\build_ci_sim.ps1
#   powershell -ExecutionPolicy Bypass -File .\build_ci_sim.ps1 -NoClean     # 不清 build/
#   powershell -ExecutionPolicy Bypass -File .\build_ci_sim.ps1 -SkipCtest  # 只编不跑
#
# ★ 为什么要有这个脚本 ★
#   阶段 G 把 110 个第三方 .c(open62541 合并版 + mbedTLS)写进了两条构建路径。
#   在此之前,本机验的一直是【增量】构建 —— 而 CI 每次都是【从零】构建。
#   ⇒ "本地绿"只证明"改过的那几个文件编得过",
#     证明不了"第三方那 110 个 .c 从零编得过"。
#     这两个是不同的命题,必须分开验。
#
#   ★ 2026-11-16 就是靠这个缺口抓出一处真缺陷 ★
#     tst_OpcUaVendor 按【字节】判 open62541.h 的哈希,
#     而 vendor 文件是纯 LF + 仓库 core.autocrlf=true
#     ⇒ CI 上 checkout 会把它写成 CRLF ⇒ 哈希必然对不上 ⇒ 流水线红。
#     本机永远绿 —— 因为本机工作区从没被重新 checkout 过。
#     详见 .gitattributes 里 2026-11-16 那段,以及 scripts/check_opcua_vendor.py 的 ⑤⑥。
#
# ★ 本脚本严格照抄 .github/workflows/build.yml 的四行命令(连路径都照抄)★
#   cmake -S hmi       -B build       -G Ninja -DCMAKE_BUILD_TYPE=Debug
#   cmake --build build --parallel
#   cmake -S hmi/tests -B build-tests  -G Ninja -DCMAKE_BUILD_TYPE=Debug
#   cmake --build build-tests --parallel
#   (然后在 build-tests 里跑 ctest --output-on-failure)
#
#   差异只有一处,且是【模拟 CI 的环境】而不是改命令:
#     CI 上 install-qt-action 会设 CMAKE_PREFIX_PATH 环境变量(指向 Qt 根);
#     本机没有那个 action,所以这里手动设成同一个变量 —— 命令行一个字没改。
#
#   ★ 为什么用 build/ 和 build-tests/ 这两个目录名 ★
#     它们就是 CI 里那两个目录名(.gitignore 里已有 build/ 与 build-*/ 两条)⇒
#     本机跑出来的路径跟流水线一模一样 ⇒ 产物路径写错这类问题会当场暴露,
#     而不是等推上去才发现 upload 步骤报"找不到文件"。

param(
    [switch]$NoClean,    # 保留已有的 build/ 与 build-tests/(默认先清 —— 要跟 CI 一样从零)
    [switch]$SkipCtest   # 只编不跑测试
)

$ErrorActionPreference = 'Continue'
$RepoRoot = $PSScriptRoot

# ====== 路径(统一由 scripts\toolchain.ps1 解析) ======
. (Join-Path $RepoRoot 'scripts\toolchain.ps1')
$CMake    = $toolchain.CMake
$NinjaExe = $toolchain.Ninja
$Vcvars   = $toolchain.Vcvars
$QtDir    = $toolchain.QtDir

$BuildMain  = Join-Path $RepoRoot 'build'
$BuildTests = Join-Path $RepoRoot 'build-tests'

foreach ($p in @($CMake, $NinjaExe, $Vcvars, $QtDir)) {
    if (-not (Test-Path $p)) {
        Write-Host ('[ERROR] 缺文件: ' + $p) -ForegroundColor Red
        exit 1
    }
}

Write-Host '[1/6] Loading MSVC env ...' -ForegroundColor Cyan
if (-not (Import-MsvcEnvironment -Vcvars $Vcvars)) {
    Write-Host '  [ERROR] vcvars64 跑了但 cl.exe 不在 PATH' -ForegroundColor Red
    exit 1
}
# ninja 与 Qt 的 bin 都要在 PATH 上(CI 上由 runner 与 install-qt-action 提供)
$env:PATH = (Split-Path $NinjaExe) + ';' + (Join-Path $QtDir 'bin') + ';' + $env:PATH
# ★ 模拟 install-qt-action 设的环境变量(CI 上就是它让 find_package 找到 Qt 的)★
$env:CMAKE_PREFIX_PATH = $QtDir
$env:QTDIR = $QtDir

Write-Host '[2/6] Cleaning build dirs ...' -ForegroundColor Cyan
if (-not $NoClean) {
    foreach ($d in @($BuildMain, $BuildTests)) {
        if (Test-Path $d) {
            Write-Host ('  rm -rf ' + $d) -ForegroundColor DarkGray
            Remove-Item -Recurse -Force $d
        }
    }
} else {
    Write-Host '  [WARN] -NoClean:保留已有构建目录 ⇒ 这不是 CI 的那种【从零】' -ForegroundColor Yellow
}

Set-Location $RepoRoot

function Invoke-Step {
    param([string]$Title, [scriptblock]$Body)
    Write-Host ('>>> ' + $Title) -ForegroundColor Cyan
    $sw = [Diagnostics.Stopwatch]::StartNew()
    & $Body
    $code = $LASTEXITCODE
    $sw.Stop()
    $sec = [math]::Round($sw.Elapsed.TotalSeconds, 1)
    if ($code -ne 0) {
        Write-Host ('  [FAIL] ' + $Title + ' exit=' + $code + '  用时 ' + $sec + ' 秒') -ForegroundColor Red
        exit $code
    }
    Write-Host ('  [OK] ' + $Title + '  用时 ' + $sec + ' 秒') -ForegroundColor Green
}

# ★ 四行命令与 CI 逐字一致 ★
Invoke-Step 'Configure (主程序)' { & $CMake -S hmi -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug }
Invoke-Step 'Build (主程序)'     { & $CMake --build build --parallel }
Invoke-Step 'Configure (tests)'  { & $CMake -S hmi/tests -B build-tests -G Ninja -DCMAKE_BUILD_TYPE=Debug }
Invoke-Step 'Build tests'        { & $CMake --build build-tests --parallel }

if (-not $SkipCtest) {
    $ctest = Join-Path (Split-Path $CMake) 'ctest.exe'
    if (-not (Test-Path $ctest)) { $ctest = 'ctest.exe' }
    $env:QT_QPA_PLATFORM = 'offscreen'
    Invoke-Step 'Run tests (ctest)' {
        Push-Location $BuildTests
        & $ctest --output-on-failure
        $c = $LASTEXITCODE
        Pop-Location
        $global:LASTEXITCODE = $c
    }
}

Write-Host ''
$exe = Join-Path $BuildMain 'hmi.exe'
if (Test-Path $exe) {
    $len = (Get-Item $exe).Length
    Write-Host ('产物: build\hmi.exe ' + $len + ' 字节  ' + (Get-Item $exe).LastWriteTime) -ForegroundColor Green
    Write-Host '  ★ 这个路径就是 CI 里 upload-artifact 用的那个(路径错了当场就能看见)' -ForegroundColor DarkGray
} else {
    Write-Host '[WARN] 没找到 build\hmi.exe —— CI 的 upload 步骤会红(if-no-files-found: error)' -ForegroundColor Yellow
}
Write-Host '[6/6] CI 模拟完成' -ForegroundColor Green
