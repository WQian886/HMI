# build_tests.ps1 -- 单元测试构建/运行(主程序 build.ps1 的测试版)
#
# 用法:
#   powershell -ExecutionPolicy Bypass -File .\build_tests.ps1              # 编译全部测试
#   powershell -ExecutionPolicy Bypass -File .\build_tests.ps1 -Test tst_ControlBaseWrite   # 只编一个
#   powershell -ExecutionPolicy Bypass -File .\build_tests.ps1 -Run         # 编译 + ctest 全跑
#   powershell -ExecutionPolicy Bypass -File .\build_tests.ps1 -Test tst_ControlBaseWrite -Run  # 只跑一个
#
# 【为什么单独一个脚本】主程序 build.ps1 建的 hmi/out/build/debug 里【没有测试】——
#   测试是独立 CMake 工程 hmi/tests/,自己一份 build_ninja/。踩过一次:
#   对着主程序目录跑 ctest 报 "No tests were found",以为测试挂了。

param(
    [string]$Test = '',   # 指定只编/跑某个测试,空 = 全部
    [switch]$Run,          # 编译完跑 ctest
    [switch]$Clean
)

# 路径统一由 scripts\toolchain.ps1 解析(原先这里抄死一遍,build.ps1 抄一遍,
# package.ps1 再抄一遍 —— 改一次机器路径要改三处)
. (Join-Path $PSScriptRoot 'scripts\toolchain.ps1')
$CMake    = $toolchain.CMake
$NinjaExe = $toolchain.Ninja
$Vcvars   = $toolchain.Vcvars
$QtDir    = $toolchain.QtDir

$TestsDir = Join-Path $PSScriptRoot 'hmi\tests'
$BuildDir = Join-Path $TestsDir 'build_ninja'

Write-Host '[1/4] Loading MSVC env ...' -ForegroundColor Cyan
if (-not (Import-MsvcEnvironment -Vcvars $Vcvars)) {
    Write-Host '  [ERROR] cl.exe not in PATH' -ForegroundColor Red; exit 1
}
$env:PATH  = (Split-Path $NinjaExe) + ';' + (Join-Path $QtDir 'bin') + ';' + $env:PATH
$env:QTDIR = $QtDir

Write-Host '[2/4] Configure ...' -ForegroundColor Cyan
if ($Clean -and (Test-Path $BuildDir)) { Remove-Item -Recurse -Force $BuildDir }
if (-not (Test-Path (Join-Path $BuildDir 'CMakeCache.txt'))) {
    Set-Location $TestsDir
    & $CMake -G Ninja -S $TestsDir -B $BuildDir -DCMAKE_BUILD_TYPE=Debug
    if ($LASTEXITCODE -ne 0) { Write-Host '  [ERROR] configure failed' -ForegroundColor Red; exit 1 }
}

Write-Host '[3/4] Build ...' -ForegroundColor Cyan
# ★ -Target '' 会报 unknown target,必须整个参数省掉而不是传空串
if ($Test) { & $CMake --build $BuildDir --parallel --target $Test }
else        { & $CMake --build $BuildDir --parallel }
if ($LASTEXITCODE -ne 0) { Write-Host '  [ERROR] build failed' -ForegroundColor Red; exit 1 }

if ($Run) {
    Write-Host '[4/4] ctest ...' -ForegroundColor Cyan
    $env:QT_QPA_PLATFORM = 'offscreen'
    $ctest = Join-Path (Split-Path $CMake) 'ctest.exe'
    if (Test-Path $ctest) {
        if ($Test) { & $ctest --test-dir $BuildDir -R "^$Test$" --output-on-failure }
        else        { & $ctest --test-dir $BuildDir --output-on-failure }
    } else {
        & $CMake --build $BuildDir --target test
    }
    exit $LASTEXITCODE
} else {
    Write-Host '[4/4] Build OK (add -Run to execute)' -ForegroundColor Green
}
