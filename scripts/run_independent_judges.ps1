# ============================================================================
# run_independent_judges.ps1 —— 一条命令跑【两个独立裁判】
#
#  这两个裁判是什么
#  ----------------
#    scripts/opcua_indep_check.py      —— asyncua(纯 Python,跟 open62541 毫无血缘)
#                                         当客户端打【真的 hmi.exe】(12 项)
#    scripts/openapi_contract_check.py —— openapi-spec-validator 校验整份 OpenAPI
#                                         文档 + jsonschema 把真程序的每个响应
#                                         按文档里的 schema 验一遍(23 项)
#
#  为什么要有这个脚本(G-42,2026-11-17)
#  ------------------------------------
#  这两个裁判是阶段 G 收口后补的【独立裁判】。它们抓到的两个真 bug
#  (G-39 真实客户端带源时间戳的写被全拒 / G-41 整份 OpenAPI 文档不合规)
#  都是仓库自己的判据看不见的。
#
#  ★ 但"裁判抓得到 bug"不等于"裁判一直在跑" ★
#    ① 它们要第三方包(asyncua / openapi-spec-validator / jsonschema),
#       装在【空目录】里用 --pkg-dir 指进去 —— 而仓库的 CI 是
#       "构建期零网络、零 Python、零构建依赖" ⇒ 流水线里本来没有它们的位置;
#    ② 于是它们只存在于文档里 ⇒ 谁想得起就手动跑一次 ⇒ 【会腐烂】:
#       裁判自己坏了(依赖升级、接口变了、程序改了)没人知道,
#       直到下一次真出事才发现它早就不灵了。
#
#  这个脚本解决的就是这两条:
#    · 【一条命令】跑完两个裁判(本地、CI 同一份);
#    · 退出码分三档 —— 0 全过 / 1【有裁判没过】(这是缺陷) /
#      2【环境没准备好】(包装不上、hmi.exe 不在、Qt DLL 找不到、程序没起来)
#      ⇒ CI 里 2 不算失败(不能因为"这台机器没装包"就让流水线红),
#        但 1 一定让流水线红。
#
#  用法
#  ----
#    powershell -ExecutionPolicy Bypass -File scripts/run_independent_judges.ps1
#    powershell -ExecutionPolicy Bypass -File scripts/run_independent_judges.ps1 -Exe build/hmi.exe
#    powershell -ExecutionPolicy Bypass -File scripts/run_independent_judges.ps1 -SkipInstall
#
#  ★ 退出码 2 的那些情况,脚本会把原因说清楚再退 2 ——
#    "环境没准备好"和"判据没过"必须分得开,否则 CI 会给出假红。
#
#  ★ 本文件必须存成【带 BOM 的 UTF-8 + CRLF】(见 scripts/check_ps1_encoding.py)。
#
#  机器可读声明(判据 scripts/check_judge_registry.py 靠它核对这份 runner)
#  ---------------------------------------------------------------------
#  JUDGE-RUNNER: scripts/run_independent_judges.ps1
#  JUDGE-RUNNER-EXIT: 0=pass 1=defect 2=env-not-ready
# ============================================================================

param(
    # hmi.exe 的路径;留空 = 自动找(hmi\out\build\debug\hmi.exe 或 build\hmi.exe)
    [string]$Exe = '',
    # 第三方包装在哪个目录(空 = .scratch\judge_pkgs)
    [string]$PkgDir = '',
    # Qt 的 bin 目录(留空 = 自动找:Qt6_DIR → scripts/toolchain.ps1 → PATH)
    [string]$QtBin = '',
    # python 的路径(留空 = PATH 里的 python)
    [string]$Python = '',
    # 跳过 pip install(包已经装好了)
    [switch]$SkipInstall
)

$ErrorActionPreference = 'Continue'

$repo = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path

function Say([string]$msg) {
    Write-Host $msg
}

# 退出去,并说清楚为什么
function Die([int]$code, [string]$msg) {
    Write-Host ''
    Write-Host ('RESULT: ' + $msg)
    exit $code
}

# ============================================================================
# ① hmi.exe —— 找不到就是"环境没准备好",不是缺陷
# ============================================================================
if ([string]::IsNullOrWhiteSpace($Exe)) {
    $cands = @(
        (Join-Path $repo 'hmi\out\build\debug\hmi.exe'),
        (Join-Path $repo 'build\hmi.exe')
    )
    foreach ($c in $cands) {
        if (Test-Path $c) { $Exe = $c; break }
    }
} elseif (-not [System.IO.Path]::IsPathRooted($Exe)) {
    $Exe = Join-Path $repo $Exe
}
if (-not (Test-Path $Exe)) {
    Die 2 'ENV-NOT-READY —— 找不到 hmi.exe(先编主程序: .\build.ps1 或 .\build_ci_sim.ps1)'
}
$Exe = (Resolve-Path $Exe).Path

# ============================================================================
# ② Qt 的 bin 目录 —— hmi.exe 找不到 Qt6Core.dll 就起不来
#    (顺序:参数 → Qt6_DIR(CI 上 install-qt-action 设的)→ toolchain.ps1 → PATH)
#    ★ 这一步【必须在跑裁判之前】:裁判起的是真的 hmi.exe,
#      缺 DLL ⇒ 程序起不来 ⇒ 裁判会退 1(缺陷)⇒ 流水线假红。
#      所以先把"环境没准备好"这件事在裁判开跑【之前】就说清楚。
# ============================================================================
if ([string]::IsNullOrWhiteSpace($QtBin)) {
    if (-not [string]::IsNullOrWhiteSpace($env:Qt6_DIR)) {
        # Qt6_DIR 形如 <qt>\lib\cmake\Qt6 ⇒ 往上是 <qt>
        $q = $env:Qt6_DIR
        for ($i = 0; $i -lt 3; $i++) { $q = (Split-Path $q -Parent) }
        $cand = Join-Path $q 'bin'
        if (Test-Path $cand) { $QtBin = $cand }
    }
}
if ([string]::IsNullOrWhiteSpace($QtBin)) {
    $tc = Join-Path $repo 'scripts\toolchain.ps1'
    if (Test-Path $tc) {
        try {
            . $tc
            if ($toolchain -and $toolchain.QtDir) {
                $cand = Join-Path $toolchain.QtDir 'bin'
                if (Test-Path $cand) { $QtBin = $cand }
            }
        } catch {
            # toolchain.ps1 点源失败不该要命 —— 下面还有 PATH 兜底
        }
    }
}

# Qt6Core.dll 在哪?找得到就把那个目录塞进 PATH(裁判起的是 hmi.exe,靠 PATH 找 DLL)
$qtDllDir = $null
$searchDirs = @()
$searchDirs += (Split-Path $Exe -Parent)
if (-not [string]::IsNullOrWhiteSpace($QtBin)) { $searchDirs += $QtBin }
foreach ($d in ($env:PATH -split ';')) {
    if (-not [string]::IsNullOrWhiteSpace($d)) { $searchDirs += $d }
}
foreach ($d in $searchDirs) {
    if (Test-Path (Join-Path $d 'Qt6Core.dll')) { $qtDllDir = $d; break }
}
if ($qtDllDir) {
    if (($env:PATH -split ';') -notcontains $qtDllDir) {
        $env:PATH = $qtDllDir + ';' + $env:PATH
    }
} else {
    Die 2 'ENV-NOT-READY —— 找不到 Qt6Core.dll(hmi.exe 靠它启动)。用 -QtBin <qt>\bin 指定,或把 Qt 的 bin 加进 PATH'
}

# ============================================================================
# ③ python
# ============================================================================
if ([string]::IsNullOrWhiteSpace($Python)) {
    $cmd = Get-Command python -ErrorAction SilentlyContinue
    if (-not $cmd) { $cmd = Get-Command py -ErrorAction SilentlyContinue }
    if (-not $cmd) { Die 2 'ENV-NOT-READY —— 找不到 python' }
    $Python = $cmd.Source
}

# ============================================================================
# ④ 第三方包 —— 装到【空目录】(第三方包是不可信数据,别装进全局环境)
#    装不上 = 环境没准备好 ⇒ 退 2(不是缺陷)
#    ★ --upgrade 是必须的:pip 的 --target 在目标目录已存在、且没给 --upgrade 时
#      会直接报错("Target directory ... already exists, specify --upgrade"),
#      于是第二次跑就变成"装不上" ⇒ 假的环境问题。
# ============================================================================
if ([string]::IsNullOrWhiteSpace($PkgDir)) {
    $PkgDir = Join-Path $repo '.scratch\judge_pkgs'
}
if (-not [System.IO.Path]::IsPathRooted($PkgDir)) {
    $PkgDir = Join-Path $repo $PkgDir
}

if (-not $SkipInstall) {
    Say '=== 装第三方包(asyncua / openapi-spec-validator / jsonschema) ==='
    Say ('  目标目录: ' + $PkgDir)
    & $Python -m pip install --disable-pip-version-check --upgrade --target $PkgDir asyncua openapi-spec-validator jsonschema
    if ($LASTEXITCODE -ne 0) {
        Die 2 'ENV-NOT-READY —— pip install 失败(没网?版本不兼容?)⇒ 这台机器没准备好,不是判据失败'
    }
}
if (-not (Test-Path $PkgDir)) {
    Die 2 ('ENV-NOT-READY —— 第三方包目录不存在: ' + $PkgDir)
}
$PkgDir = (Resolve-Path $PkgDir).Path

# ============================================================================
# ⑤ 跑两个裁判
# ============================================================================
$judges = @(
    @{ name = 'opcua_indep_check.py';      rel = 'scripts\opcua_indep_check.py' },
    @{ name = 'openapi_contract_check.py'; rel = 'scripts\openapi_contract_check.py' }
)

Say ''
Say '=== 准备就绪 ==='
Say ('  hmi.exe = ' + $Exe)
Say ('  python  = ' + $Python)
Say ('  pkg 目录= ' + $PkgDir)
Say ('  Qt DLL  = ' + $qtDllDir)

$results = @()
foreach ($j in $judges) {
    $script = Join-Path $repo $j.rel
    Say ''
    Say ('=== 裁判 ' + $j.name + ' ===')
    if (-not (Test-Path $script)) {
        Say ('★ 裁判脚本不存在: ' + $script)
        $results += ,@{ name = $j.name; rc = 2 }
        continue
    }
    & $Python -X utf8 -I $script --pkg-dir $PkgDir --exe $Exe
    $rc = $LASTEXITCODE
    if ($null -eq $rc) { $rc = 0 }
    $results += ,@{ name = $j.name; rc = $rc }
}

# ============================================================================
# ⑥ 汇总 —— 缺陷(1)优先于环境(2)
# ============================================================================
Say ''
Say '=== 汇总 ==='
foreach ($r in $results) {
    Say ('  ' + $r.name + ' => exit=' + $r.rc)
}

$failed = @($results | Where-Object { $_.rc -eq 1 })
$notReady = @($results | Where-Object { $_.rc -eq 2 })
$weird = @($results | Where-Object { $_.rc -ne 0 -and $_.rc -ne 1 -and $_.rc -ne 2 })

if ($failed.Count -gt 0) {
    $names = ($failed | ForEach-Object { $_.name }) -join ', '
    Die 1 ('FAIL —— 有裁判没过: ' + $names + ' => 这是【缺陷】,不是环境问题')
}
if ($notReady.Count -gt 0 -or $weird.Count -gt 0) {
    $names = ((@($notReady) + @($weird)) | ForEach-Object { $_.name }) -join ', '
    Die 2 ('ENV-NOT-READY —— 有些裁判没跑成(环境没准备好,不算缺陷): ' + $names)
}

Say ''
Say 'RESULT: PASS —— 两个独立裁判都过了(别的实现看得懂我们)'
exit 0
