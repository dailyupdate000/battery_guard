# build.ps1 -- build and run the PC tests (tests/host). No hardware needed.
#
# Needs a C compiler for the PC. Default: "python -m ziglang cc"
#   (offline install: pip install ziglang-*.whl from tools\offline\ or
#    any wheel you downloaded once). Another compiler: set $env:CC_HOST,
#   e.g. $env:CC_HOST = 'gcc'  (MinGW / MSYS2) or 'clang'.
# Python for zig: $env:BG_PYTHON (default: python).
#
# Usage: powershell -ExecutionPolicy Bypass -File tests\host\build.ps1
$ErrorActionPreference = 'Stop'
$root = Resolve-Path "$PSScriptRoot\..\.."
$fw = Join-Path $root 'firmware'
$py = if ($env:BG_PYTHON) { $env:BG_PYTHON } else { 'python' }
$cc = if ($env:CC_HOST) { $env:CC_HOST -split ' ' } else { @($py, '-m', 'ziglang', 'cc') }
$out = Join-Path $root 'build\host'
New-Item -ItemType Directory -Force $out | Out-Null
$exe = Join-Path $out 'bg_tests.exe'
$src = @("$PSScriptRoot\test_main.c", "$PSScriptRoot\fake_hal.c",
         "$fw\core\chem.c", "$fw\core\protect.c", "$fw\core\sense.c", "$fw\core\fmt.c",
         "$fw\core\motion.c", "$fw\core\storage.c", "$fw\drivers\bme280.c", "$fw\drivers\mpu6050.c",
         "$fw\app\app.c", "$fw\app\cli.c")
$inc = @("-I$fw\core", "-I$fw\hal", "-I$fw\app", "-I$fw\drivers", "-I$PSScriptRoot")
$flags = @('-std=c11', '-O1', '-g', '-Wall', '-Wextra', '-Werror', '-Wno-unused-parameter',
           '-fsanitize=undefined', '-fno-sanitize-trap=undefined')
if ($env:CC_HOST) { $flags = $flags | Where-Object { $_ -notlike '-fno-sanitize-trap*' -and $_ -notlike '-fsanitize*' } }
& $cc[0] ($cc[1..($cc.Length - 1)] + $flags + $inc + $src + @('-o', $exe, '-lm'))
if ($LASTEXITCODE -ne 0) { Write-Host 'BUILD FAILED'; exit 1 }
& $exe
exit $LASTEXITCODE
