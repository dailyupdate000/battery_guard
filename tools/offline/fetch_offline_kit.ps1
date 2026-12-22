# fetch_offline_kit.ps1 -- download ONCE, while online, everything needed to
# build, flash and debug Battery Guardian with no internet afterwards.
#
# Usage (from the project folder):
#   powershell -ExecutionPolicy Bypass -File tools\offline\fetch_offline_kit.ps1 [-Out offline_kit] [-SkipPacks]
#
# Result: offline_kit\  (copy it to a USB stick)
#   packs\     ARM.CMSIS 5.9.0, Keil.STM32F1xx_DFP 2.4.1, Keil.STM32F4xx_DFP 2.17.1
#              -> Keil Pack Installer: File > Import (needed for the device
#                 entry, flash algorithm and debugger register view)
#   python\    the "ziglang" and "pypdf" wheels for this PC:
#              pip install --no-index --find-links offline_kit\python ziglang pypdf
#   datasheets are NOT downloaded: they are already in docs\datasheets\ (27 PDFs).
#   SHA256SUMS.txt
#
# Not downloadable without an account (get them yourself while online):
#   Keil MDK installer (keil.com, form), STM32CubeProgrammer (st.com, login),
#   ST-Link USB driver (st.com, login: STSW-LINK009), PuTTY (putty.org).
[CmdletBinding()]
param([string]$Out = 'offline_kit', [switch]$SkipPacks)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$root = Resolve-Path "$PSScriptRoot\..\.."
if (-not [IO.Path]::IsPathRooted($Out)) { $Out = Join-Path $root $Out }
$failed = @()

$items = @()
if (-not $SkipPacks) {
    $items += @(
        @{ dir = 'packs'; url = 'https://www.keil.com/pack/ARM.CMSIS.5.9.0.pack' },
        @{ dir = 'packs'; url = 'https://www.keil.com/pack/Keil.STM32F1xx_DFP.2.4.1.pack' },
        @{ dir = 'packs'; url = 'https://www.keil.com/pack/Keil.STM32F4xx_DFP.2.17.1.pack' }
    )
}
foreach ($it in $items) {
    $d = Join-Path $Out $it.dir
    New-Item -ItemType Directory -Force $d | Out-Null
    $name = if ($it.name) { $it.name } else { Split-Path $it.url -Leaf }
    $f = Join-Path $d $name
    if (Test-Path $f) { Write-Host "have  $name"; continue }
    Write-Host "get   $name"
    try { Invoke-WebRequest -Uri $it.url -OutFile $f -UseBasicParsing -UserAgent 'Mozilla/5.0' }
    catch { Write-Host "FAIL  $name : $($_.Exception.Message)"; $failed += $name; Remove-Item $f -ErrorAction SilentlyContinue }
}

$py = if ($env:BG_PYTHON) { $env:BG_PYTHON } else { 'python' }
$wd = Join-Path $Out 'python'
New-Item -ItemType Directory -Force $wd | Out-Null
Write-Host "get   python wheels (ziglang, pypdf)"
& $py -m pip download --dest $wd ziglang pypdf
if ($LASTEXITCODE -ne 0) { $failed += 'python wheels' }

$sums = Get-ChildItem -Recurse -File $Out | Where-Object { $_.Name -ne 'SHA256SUMS.txt' } | ForEach-Object {
    "{0}  {1}" -f (Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLower(), $_.FullName.Substring($Out.Length + 1) }
$sums | Set-Content -Encoding ascii (Join-Path $Out 'SHA256SUMS.txt')
if ($failed) { Write-Host "`nFAILED: $($failed -join ', ')"; exit 1 }
Write-Host "`nOffline kit complete: $Out"
