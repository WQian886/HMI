# backup_field_data.ps1 -- 现场数据备份(只读监控部署用)
#
# 用法:
#   powershell -ExecutionPolicy Bypass -File .\scripts\backup_field_data.ps1
#   powershell -ExecutionPolicy Bypass -File .\scripts\backup_field_data.ps1 -ProjectDir D:\HMI -Keep 30
#
# 备份什么:
#   · 数据目录 %LOCALAPPDATA%\QianWei\HMI 根下的文件
#     (users.json / history.db 及其 -wal -shm / audit-*.log / api_tokens.json / 日志配置)
#   · 数据目录下的 crash\ 整个目录
#   · 数据目录 logs\ 里最近 7 天的日志
#   · -ProjectDir 下的 *.json(工程文件,也就是点表)
#
# 产物:<Out>\hmi-backup-<yyyyMMdd-HHmmss>.zip,只保留最近 -Keep 份。
#
# ★ 为什么要有它:程序里没有备份功能。现场只读部署里真正丢了会要命的是
#   工程文件(点表)和 history.db(历史数据),而它们都是程序【外面】的普通文件。
# ★ history.db 是 SQLite,程序在跑时拷的是"热副本":拷的是当时那几个文件,
#   不保证是一个一致的事务快照。要绝对一致就停掉程序再备份 ——
#   现场只读部署每天凌晨跑一次、丢了也只是丢几小时历史,可以接受。
# ★ 本文件按仓库规矩写成 UTF-8 + BOM + CRLF(scripts\check_ps1_encoding.py 会查)。

param(
    [string]$DataDir    = (Join-Path $env:LOCALAPPDATA 'QianWei\HMI'),
    [string]$ProjectDir = '',
    [string]$Out        = (Join-Path (Split-Path (Join-Path $env:LOCALAPPDATA 'QianWei\HMI') -Parent) 'HMI-backup'),
    [int]$Keep          = 14
)

$ErrorActionPreference = 'Stop'

if (-not (Test-Path $DataDir)) {
    Write-Host "[ERROR] 数据目录不存在: $DataDir" -ForegroundColor Red
    exit 2
}
if (-not (Test-Path $Out)) { New-Item -ItemType Directory -Force -Path $Out | Out-Null }

$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$stage = Join-Path $env:TEMP ("hmi-backup-" + $stamp)
New-Item -ItemType Directory -Force -Path $stage | Out-Null

try {
    # ---- 1. 数据目录 ----
    $dstData = Join-Path $stage 'data'
    New-Item -ItemType Directory -Force -Path $dstData | Out-Null

    $rootFiles = Get-ChildItem $DataDir -File
    foreach ($f in $rootFiles) {
        Copy-Item $f.FullName -Destination $dstData -Force
        Write-Host ("  + " + $f.Name)
    }
    if (-not $rootFiles) { Write-Host '  - 数据目录根下没有文件' }

    $crash = Join-Path $DataDir 'crash'
    if (Test-Path $crash) {
        Copy-Item $crash -Destination $dstData -Recurse -Force
        Write-Host '  + crash\'
    }

    $logs = Join-Path $DataDir 'logs'
    if (Test-Path $logs) {
        $cut = (Get-Date).AddDays(-7)
        $dstLogs = Join-Path $dstData 'logs'
        New-Item -ItemType Directory -Force -Path $dstLogs | Out-Null
        $recent = Get-ChildItem $logs -File | Where-Object { $_.LastWriteTime -ge $cut }
        foreach ($l in $recent) { Copy-Item $l.FullName -Destination $dstLogs -Force }
        Write-Host ("  + logs\(最近 7 天 " + $recent.Count + " 个)")
    }

    # ---- 2. 工程文件(点表) ----
    if ($ProjectDir) {
        if (Test-Path $ProjectDir) {
            $dstProj = Join-Path $stage 'project'
            New-Item -ItemType Directory -Force -Path $dstProj | Out-Null
            $projs = Get-ChildItem $ProjectDir -File -Filter '*.json'
            foreach ($p in $projs) { Copy-Item $p.FullName -Destination $dstProj -Force }
            Write-Host ("  + 工程文件 " + $projs.Count + " 个 <- " + $ProjectDir)
        } else {
            Write-Host ("  [WARN] 工程目录不存在,没备份工程文件: " + $ProjectDir) -ForegroundColor Yellow
        }
    } else {
        Write-Host '  [WARN] 没给 -ProjectDir:工程文件(点表)【没有备份】' -ForegroundColor Yellow
    }

    # ---- 3. 打包 ----
    $zip = Join-Path $Out ("hmi-backup-" + $stamp + ".zip")
    Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $zip -Force
    Write-Host ("[OK] " + $zip) -ForegroundColor Green

    # ---- 4. 只留最近 N 份 ----
    $old = Get-ChildItem $Out -File -Filter 'hmi-backup-*.zip' |
           Sort-Object LastWriteTime -Descending | Select-Object -Skip $Keep
    foreach ($o in $old) {
        Remove-Item $o.FullName -Force
        Write-Host ("  - 删除旧备份 " + $o.Name)
    }
} finally {
    if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
}
