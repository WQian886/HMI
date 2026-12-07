# build_msbuild.ps1 -- VS 那条构建路径(hmi\hmi.vcxproj)的构建入口
#
# 为什么要有这个脚本:
#   build.ps1 走 CMake+Ninja、build_tests.ps1 走测试工程的 CMake ——
#   这两条都【不碰 hmi.vcxproj】⇒ VS IDE 那条路平时根本不跑。
#   于是"只在某个配置下才出现"的编译错误没人发现:
#   2026-11-16(G-37)那一次就是 —— Debug 一直是绿的,
#   Release 挂在 C4703 上(/O2 /GL 把一条 /W4 警告升级成了 error,
#   而那条警告是真的:open62541 的 getNodeContext() 在节点不存在时【不写出参】)。
#   ⇒ 默认【两个配置都编】:Debug 编得过不代表 Release 编得过。
#
# 用法:
#   powershell -ExecutionPolicy Bypass -File .\build_msbuild.ps1              # Debug + Release 都编
#   powershell -ExecutionPolicy Bypass -File .\build_msbuild.ps1 -Config Debug
#   powershell -ExecutionPolicy Bypass -File .\build_msbuild.ps1 -Config Release
#
# ★ 工具链路径统一由 scripts\toolchain.ps1 解析,别在这儿抄死。
# ★ 需要环境变量 QtMsBuild 指向 Qt VS Tools 的目录(默认 %LOCALAPPDATA%\QtMsBuild),
#   否则 vcxproj 里 <QtModules> 那套路径解析不出来 ⇒ 报"找不到 QHttpServer"。
# ★ 改了 <QtModules> 之后【第一次】构建会用旧的 include 路径表(缓存),
#   报"找不到头文件"时【再编一次】就好 —— 不是玄学,是缓存。

param(
    [ValidateSet('Debug', 'Release', 'Both')]
    [string]$Config = 'Both'
)

$ErrorActionPreference = 'Continue'
. (Join-Path $PSScriptRoot 'scripts\toolchain.ps1')

$vcxproj = Join-Path $PSScriptRoot 'hmi\hmi.vcxproj'
if (-not (Test-Path $vcxproj)) {
    Write-Host "[ERROR] 找不到 $vcxproj" -ForegroundColor Red
    exit 2
}

Write-Host '[1/3] Loading MSVC env ...' -ForegroundColor Cyan
if (-not (Import-MsvcEnvironment -Vcvars $toolchain.Vcvars)) {
    Write-Host '  [ERROR] cl.exe not in PATH' -ForegroundColor Red
    exit 1
}

$MSBuildExe = $toolchain.MSBuild
if (-not $MSBuildExe -or -not (Test-Path $MSBuildExe)) {
    Write-Host '  [ERROR] 找不到 MSBuild.exe(用 HMI_MSBUILD 环境变量指一下)' -ForegroundColor Red
    exit 1
}

if (-not $env:QtMsBuild) {
    Write-Host '  [WARN] 没有 QtMsBuild 环境变量 ⇒ vcxproj 解析不出 <QtModules> 的路径' -ForegroundColor Yellow
    Write-Host "         (默认应在 $env:LOCALAPPDATA\QtMsBuild)" -ForegroundColor Yellow
}

if ($Config -eq 'Both') { $configs = @('Debug', 'Release') } else { $configs = @($Config) }

$failed = @()
foreach ($cfg in $configs) {
    Write-Host "[2/3] MSBuild $cfg (x64) ..." -ForegroundColor Cyan
    & $MSBuildExe $vcxproj /p:Configuration=$cfg /p:Platform=x64 /m:1 /v:minimal /nologo
    if ($LASTEXITCODE -ne 0) {
        $failed += $cfg
        Write-Host "  [FAIL] $cfg exit=$LASTEXITCODE" -ForegroundColor Red
    } else {
        $exe = Join-Path $PSScriptRoot ("hmi\x64\$cfg\hmi.exe")
        if (Test-Path $exe) {
            $len = (Get-Item $exe).Length
            Write-Host ("  [OK] $cfg exit=0   hmi.exe {0:N0} 字节" -f $len) -ForegroundColor Green
        } else {
            Write-Host "  [WARN] $cfg exit=0,但没找到 hmi.exe" -ForegroundColor Yellow
        }
    }
}

Write-Host '[3/3] 结果' -ForegroundColor Cyan
if ($failed.Count -gt 0) {
    Write-Host ("  MSBuild 失败: {0}" -f ($failed -join ', ')) -ForegroundColor Red
    exit 1
}
Write-Host '  全部配置通过' -ForegroundColor Green
exit 0
