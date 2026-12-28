# Build v1.5.1 single-file DaFeiYuPet.exe (WinForms + WebView2 + embedded web).
# Pure ASCII for Windows PowerShell 5.1. Tested on Windows 10/11.
param(
    [switch]$SkipWebZip
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $root
$utf8 = New-Object System.Text.UTF8Encoding($false)

$csc = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
if (!(Test-Path -LiteralPath $csc)) { throw "csc.exe not found: $csc" }
$core = Join-Path $root 'src\webview2\Microsoft.Web.WebView2.Core.dll'
$loader = Join-Path $root 'src\webview2\WebView2Loader.dll'
$appIcon = Join-Path $root 'src\res\app.ico'
$qqHelper = Join-Path $root 'scripts\qq_media.ps1'
foreach ($f in @($core, $loader, $appIcon, $qqHelper, (Join-Path $root 'src\host\Program.cs'), (Join-Path $root 'web\index.html'))) {
    if (!(Test-Path -LiteralPath $f)) { throw "missing build input: $f" }
}

$buildDir = Join-Path $root 'build'
$distDir = Join-Path $root 'dist'
New-Item -ItemType Directory -Force -Path $buildDir | Out-Null
New-Item -ItemType Directory -Force -Path $distDir | Out-Null
$zip = Join-Path $buildDir 'web-assets.zip'
if (!$SkipWebZip -or !(Test-Path -LiteralPath $zip)) {
    if (Test-Path -LiteralPath $zip) { Remove-Item -LiteralPath $zip -Force }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [System.IO.Compression.ZipFile]::CreateFromDirectory((Join-Path $root 'web'), $zip, [System.IO.Compression.CompressionLevel]::Optimal, $false, $utf8)
}

$out = Join-Path $distDir ('{0}.exe' -f ([char]0x5927 + [char]0x80A5 + [char]0x9C7C + [char]0x684C + [char]0x5BA0))
$args = @(
    '/nologo', '/target:winexe', '/platform:anycpu', '/optimize+', '/codepage:65001', '/utf8output',
    ('/out:' + $out),
    ('/win32icon:' + $appIcon),
    ('/reference:' + $core),
    '/reference:System.dll', '/reference:System.Core.dll', '/reference:System.Drawing.dll',
    '/reference:System.Windows.Forms.dll', '/reference:System.Web.Extensions.dll',
    '/reference:Microsoft.VisualBasic.dll',
    '/reference:System.IO.Compression.dll', '/reference:System.IO.Compression.FileSystem.dll',
    ('/resource:' + $core + ',WhalePet.Microsoft.Web.WebView2.Core.dll'),
    ('/resource:' + $loader + ',WhalePet.WebView2Loader.dll'),
    ('/resource:' + $zip + ',WhalePet.WebAssets.zip'),
    ('/resource:' + $appIcon + ',WhalePet.AppIcon.ico'),
    ('/resource:' + $qqHelper + ',WhalePet.qq_media.ps1'),
    (Join-Path $root 'src\host\Program.cs')
)
& $csc @args
if ($LASTEXITCODE -ne 0) { throw "csc failed with exit code $LASTEXITCODE" }
$item = Get-Item -LiteralPath $out
$hash = (Get-FileHash -LiteralPath $out -Algorithm SHA256).Hash.ToLowerInvariant()
Write-Host ('Built: {0}' -f $item.FullName)
Write-Host ('Size:  {0} bytes' -f $item.Length)
Write-Host ('SHA256: {0}' -f $hash)
Write-Host ('Web zip: {0} bytes' -f (Get-Item -LiteralPath $zip).Length)
