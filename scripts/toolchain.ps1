# scripts/toolchain.ps1 -- 工具链路径解析(全仓库唯一真源)
#
# 用法(被别的 .ps1 点源):
#   . (Join-Path $RepoRoot 'scripts\toolchain.ps1')
#   $toolchain.CMake    # cmake.exe
#   $toolchain.Ninja    # ninja.exe
#   $toolchain.Vcvars   # vcvars64.bat
#   $toolchain.QtDir    # Qt 根目录(带 lib\cmake\Qt6)
#   $toolchain.MSBuild  # MSBuild.exe(vcxproj 那条路用它)
#
# ★ 为什么要有这个文件 ★
#   2026-11-12 之前,cmake / ninja / vcvars / Qt 这四个路径被【逐字抄了 4 遍】:
#     build.ps1、build_tests.ps1、hmi/installer/package.ps1,
#     以及一个早已没人用的 build_tests_local.cmd。
#   抄 4 遍的代价:换一次机器路径要改 4 个地方,漏一个就有一半入口直接挂。
#   而 build_tests_local.cmd 里还抄了【仓库自己的绝对路径】
#   (E:\qianwie\hmi\hmi\tests)⇒ 换个用户名 / 换台机器,那个脚本必挂。
#   三个 .ps1 里"把 vcvars 的环境灌进当前进程"那段逻辑也各抄了一遍,
#   而且【抄出了两个版本】:build.ps1 只放行 9 个变量,另外两个全量灌。
#
# ★ 解析顺序(每一项都一样)★
#   ① 显式覆盖环境变量:HMI_CMAKE / HMI_NINJA / HMI_VCVARS / HMI_QTDIR / HMI_MSBUILD
#   ② PATH 里找
#   ③ vswhere 查 VS 安装目录(要带 C++ 工具链的那个)
#   ④ 本机兜底(老路径,仅当上面都没命中)
#   ⑤ 都找不到 ⇒ 返回 $null,由调用方报错退出
#      —— 绝不拿一个空路径去跑 cmake(那只会得到一句看不懂的错)。

# ---- VS 安装目录(vswhere) ----------------------------------------------
function Get-VsInstallPath {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    if (-not (Test-Path $vswhere)) { return $null }
    $out = & $vswhere -latest -products * `
        -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
        -property installationPath 2>$null
    if ($LASTEXITCODE -ne 0 -or -not $out) { return $null }
    return ($out | Select-Object -First 1)
}

# ---- 可执行文件解析 ------------------------------------------------------
function Resolve-Exec {
    param(
        [string]$Name,
        [string]$EnvVar,
        [string]$VsRelative,
        [string]$VsRoot,
        [string]$Fallback
    )
    # ① 显式覆盖
    $v = [Environment]::GetEnvironmentVariable($EnvVar)
    if ($v -and (Test-Path $v)) { return $v }
    # ② PATH
    $cmd = Get-Command $Name -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    # ③ vswhere
    if ($VsRoot) {
        $p = Join-Path $VsRoot $VsRelative
        if (Test-Path $p) { return $p }
    }
    # ④ 兜底
    if ($Fallback -and (Test-Path $Fallback)) { return $Fallback }
    return $null
}

# ---- Qt 根目录 -----------------------------------------------------------
function Test-QtDir {
    param([string]$Path)
    if (-not $Path) { return $false }
    if (-not (Test-Path $Path)) { return $false }
    # 像 Qt 的判定:得真的有 lib\cmake\Qt6(只有 bin\windeployqt.exe 不算数)
    return (Test-Path (Join-Path $Path 'lib\cmake\Qt6'))
}

function Resolve-QtDir {
    # ① 显式覆盖
    foreach ($v in @($env:HMI_QTDIR, $env:QTDIR)) {
        if (Test-QtDir $v) { return (Resolve-Path $v).Path }
    }
    # ③ 扫盘:<盘>\Qt\<版本>\msvc*_64
    $found = @()
    foreach ($root in @('D:\Qt', 'C:\Qt')) {
        if (-not (Test-Path $root)) { continue }
        foreach ($ver in (Get-ChildItem $root -Directory -ErrorAction SilentlyContinue)) {
            if ($ver.Name -notmatch '^\d+\.\d+') { continue }
            foreach ($kit in (Get-ChildItem $ver.FullName -Directory -Filter 'msvc*_64' -ErrorAction SilentlyContinue)) {
                if (Test-QtDir $kit.FullName) {
                    $found += [pscustomobject]@{ Path = $kit.FullName; Ver = $ver.Name }
                }
            }
        }
    }
    if ($found.Count -gt 0) {
        # 优先 6.8.x(hmi/CMakeLists.txt 的兜底路径就是它),其次版本号最大的
        $pick = $found | Where-Object { $_.Ver -like '6.8*' } | Select-Object -First 1
        if (-not $pick) {
            $pick = $found | Sort-Object { [version]$_.Ver } -Descending | Select-Object -First 1
        }
        return $pick.Path
    }
    # ④ 兜底
    $fallback = 'D:\Qt\6.8.3\msvc2022_64'
    if (Test-QtDir $fallback) { return $fallback }
    return $null
}

# ---- 汇总 ----------------------------------------------------------------
function Get-ToolchainPaths {
    $vs = Get-VsInstallPath
    $t = [ordered]@{}
    $t.CMake = Resolve-Exec -Name 'cmake.exe' -EnvVar 'HMI_CMAKE' `
        -VsRelative 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe' `
        -VsRoot $vs `
        -Fallback 'D:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
    $t.Ninja = Resolve-Exec -Name 'ninja.exe' -EnvVar 'HMI_NINJA' `
        -VsRelative 'Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe' `
        -VsRoot $vs `
        -Fallback 'D:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe'
    $t.Vcvars = Resolve-Exec -Name 'vcvars64.bat' -EnvVar 'HMI_VCVARS' `
        -VsRelative 'VC\Auxiliary\Build\vcvars64.bat' `
        -VsRoot $vs `
        -Fallback 'D:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat'
    # MSBuild 自己【不在】vcvars 的 PATH 里(vcvars 只给编译/链接工具),
    # 所以它得单独解析 —— 找它是为了跑 hmi\hmi.vcxproj(VS IDE 那条路)。
    $t.MSBuild = Resolve-Exec -Name 'MSBuild.exe' -EnvVar 'HMI_MSBUILD' `
        -VsRelative 'MSBuild\Current\Bin\MSBuild.exe' `
        -VsRoot $vs `
        -Fallback 'D:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe'
    $t.QtDir = Resolve-QtDir
    return $t
}

# ---- 把 vcvars 的环境灌进当前进程 ----------------------------------------
# ★ 三个入口统一走这里 ★(原先 build.ps1 只放行 9 个变量,另两个全量灌 —— 不一致)
function Import-MsvcEnvironment {
    param([string]$Vcvars)
    if (-not $Vcvars -or -not (Test-Path $Vcvars)) { return $false }
    $setOutput = cmd.exe /c ('"' + $Vcvars + '" >NUL & set')
    foreach ($line in ($setOutput -split "`r?`n")) {
        if ($line -match '^([^=]+)=(.*)$') {
            [System.Environment]::SetEnvironmentVariable($matches[1], $matches[2], 'Process')
        }
    }
    return [bool](Get-Command cl.exe -ErrorAction SilentlyContinue)
}

# 点源即生效
$toolchain = Get-ToolchainPaths
