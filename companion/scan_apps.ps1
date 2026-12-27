$ErrorActionPreference = 'SilentlyContinue'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8

# Build map of Start Menu shortcut names -> real .exe target paths (for icon extraction & direct launch)
$exeMap = @{}
$wsh = New-Object -ComObject WScript.Shell
$startDirs = @(
    "$env:ProgramData\Microsoft\Windows\Start Menu\Programs",
    "$env:APPDATA\Microsoft\Windows\Start Menu\Programs"
)
foreach ($dir in $startDirs) {
    if (-not (Test-Path $dir)) { continue }
    Get-ChildItem -Path $dir -Filter *.lnk -Recurse | ForEach-Object {
        try {
            $sc = $wsh.CreateShortcut($_.FullName)
            $tp = $sc.TargetPath
            if ($tp -and $tp.ToLower().EndsWith(".exe") -and (Test-Path $tp)) {
                $base = $_.BaseName.Trim()
                if ($base -notmatch 'uninstall|readme|help|manual|website|license|documentation') {
                    if (-not $exeMap.ContainsKey($base.ToLower())) {
                        $exeMap[$base.ToLower()] = $tp
                    }
                }
            }
        } catch {}
    }
}

$seen = @{}
$results = New-Object System.Collections.ArrayList

# 1. All installed apps from Windows StartApps (includes Desktop, Electron, Store/MSIX, ChatGPT, Bambu Studio, Canva, etc.)
Get-StartApps | Sort-Object Name | ForEach-Object {
    $name = ($_.Name -replace '\s+', ' ').Trim()
    $appId = $_.AppID
    if (-not $name -or -not $appId) { return }
    if ($name -match 'uninstall|readme|help|manual|website|documentation|release notes') { return }
    $key = $name.ToLower()
    if ($seen.ContainsKey($key)) { return }
    $seen[$key] = $true

    $exePath = ""
    if ($appId.ToLower().EndsWith(".exe") -and (Test-Path $appId)) {
        $exePath = $appId
    } elseif ($exeMap.ContainsKey($key)) {
        $exePath = $exeMap[$key]
    }

    [void]$results.Add([PSCustomObject]@{
        name   = $name
        target = "appfolder:$appId"
        exe    = $exePath
    })
}

# 2. Any Start Menu .lnk apps not already in Get-StartApps
foreach ($k in $exeMap.Keys) {
    if (-not $seen.ContainsKey($k)) {
        $seen[$k] = $true
        $exe = $exeMap[$k]
        $displayName = [System.IO.Path]::GetFileNameWithoutExtension($exe)
        [void]$results.Add([PSCustomObject]@{
            name   = $displayName
            target = $exe
            exe    = $exe
        })
    }
}

$sorted = $results | Sort-Object name
Write-Output ($sorted | ConvertTo-Json -Compress -Depth 3)
