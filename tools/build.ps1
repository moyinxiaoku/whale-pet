# Build the native Windows pet. ASCII-only on purpose: Windows PowerShell 5.1
# misreads UTF-8 scripts that contain non-ASCII characters and have no BOM.
#
# Usage:
#   powershell -ExecutionPolicy Bypass -File tools\build.ps1
#   powershell -ExecutionPolicy Bypass -File tools\build.ps1 -RebuildAssets
#
# Output: dist\<DaFeiYuPet>.exe  (the Chinese file name is assembled from
# Unicode code points below; the product name means "Big Fat Fish Pet").
param(
    [switch]$RebuildAssets
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

# Output name: Da Fei Yu Zhuo Chong (.exe), assembled from the code points above.
$outName = (-join [char[]](0x5927, 0x80A5, 0x9C7C, 0x684C, 0x5BA0)) + '.exe'
$buildDir = Join-Path $root 'build'
$distDir = Join-Path $root 'dist'
$resObj = Join-Path $buildDir 'app_res.o'
$outExe = Join-Path $distDir $outName
New-Item -ItemType Directory -Force -Path $buildDir, $distDir | Out-Null

function Find-Tool {
    param([string]$Name, [string[]]$Candidates)
    foreach ($c in $Candidates) {
        if ($c -and (Test-Path -LiteralPath $c)) { return $c }
    }
    $cmd = Get-Command $Name -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    return $null
}

$gxxCandidates = @('D:\w64devkit\bin\g++.exe')
$windresCandidates = @('D:\w64devkit\bin\windres.exe')
if ($env:W64DEVKIT_HOME) {
    $gxxCandidates = @((Join-Path $env:W64DEVKIT_HOME 'bin\g++.exe')) + $gxxCandidates
    $windresCandidates = @((Join-Path $env:W64DEVKIT_HOME 'bin\windres.exe')) + $windresCandidates
}
$gxx = Find-Tool 'g++.exe' $gxxCandidates
$windres = Find-Tool 'windres.exe' $windresCandidates
if (-not $gxx -or -not $windres) {
    throw 'MinGW-w64 g++ / windres not found. Install w64devkit or add its bin directory to PATH.'
}

if ($RebuildAssets) {
    $pyCandidates = @('python.exe')
    if ($env:DSH_PYTHON) { $pyCandidates = @($env:DSH_PYTHON) + $pyCandidates }
    if ($env:USERPROFILE) {
        $pyCandidates = @((Join-Path $env:USERPROFILE '.dsh\dsh-runtimes\dsh-primary-runtime\dependencies\python\python.exe')) + $pyCandidates
    }
    $py = Find-Tool 'python.exe' $pyCandidates
    if (-not $py) { throw 'Python not found; set DSH_PYTHON or pass a python.exe on PATH.' }
    Write-Host '[1/4] Rebuilding cutout from assets\source.jpg ...'
    & $py (Join-Path $root 'tools\make_cutout.py')
    if ($LASTEXITCODE -ne 0) { throw 'make_cutout.py failed.' }
    Write-Host '[2/4] Rebuilding embedded PNG/ICO resources ...'
    & $py (Join-Path $root 'tools\make_assets.py')
    if ($LASTEXITCODE -ne 0) { throw 'make_assets.py failed.' }
}
else {
    Write-Host '[1/4] Reusing src\res assets (pass -RebuildAssets to regenerate).'
    Write-Host '[2/4] Reusing src\res assets.'
}

Write-Host '[3/4] Compiling app.rc ...'
& $windres -I (Join-Path $root 'src') -O coff (Join-Path $root 'src\app.rc') -o $resObj
if ($LASTEXITCODE -ne 0) { throw 'windres failed.' }

Write-Host '[4/4] Compiling and linking app.cpp ...'
$gargs = @(
    '-std=c++17', '-Os', '-s', '-mwindows',
    '-fno-exceptions', '-fno-rtti', '-fno-asynchronous-unwind-tables',
    '-ffunction-sections', '-fdata-sections',
    '-Wl,--gc-sections', '-Wl,--dynamicbase', '-Wl,--nxcompat',
    '-static', '-static-libgcc', '-static-libstdc++',
    '-o', $outExe,
    (Join-Path $root 'src\app.cpp'), $resObj,
    '-lgdiplus', '-luser32', '-lgdi32', '-lshell32',
    '-lole32', '-luuid', '-lshlwapi', '-limm32', '-ladvapi32',
    '-Wl,-s'
)
& $gxx @gargs
if ($LASTEXITCODE -ne 0) { throw 'g++ failed.' }

$item = Get-Item -LiteralPath $outExe
$hash = (Get-FileHash -LiteralPath $outExe -Algorithm SHA256).Hash
Write-Host ('Built: {0}' -f $item.FullName)
Write-Host ('Size:  {0} bytes ({1:N1} KiB)' -f $item.Length, ($item.Length / 1KB))
Write-Host ('SHA256: {0}' -f $hash)
