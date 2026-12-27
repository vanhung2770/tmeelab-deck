param(
    [Parameter(Mandatory=$true)]
    [string]$ExePath
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing

try {
    if (-not (Test-Path $ExePath)) {
        Write-Output '{"ok":false,"error":"File not found"}'
        exit 0
    }
    $ico = [System.Drawing.Icon]::ExtractAssociatedIcon($ExePath)
    if ($null -eq $ico) {
        Write-Output '{"ok":false,"error":"No icon"}'
        exit 0
    }
    $bmp = $ico.ToBitmap()
    $ms = New-Object System.IO.MemoryStream
    $bmp.Save($ms, [System.Drawing.Imaging.ImageFormat]::Png)
    $b64 = [Convert]::ToBase64String($ms.ToArray())
    $ms.Dispose()
    $bmp.Dispose()
    $ico.Dispose()
    Write-Output ("{""ok"":true,""dataUrl"":""data:image/png;base64,$b64""}")
} catch {
    $msg = $_.Exception.Message.Replace('"', '\"')
    Write-Output ("{""ok"":false,""error"":""$msg""}")
}
