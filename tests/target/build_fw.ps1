# build_fw.ps1 -- build the real firmware images (.elf / .hex / .bin) WITHOUT
# Keil, using zig (clang + lld) as an ARM cross-compiler. Also usable as a
# quick "does it compile and fit?" check before opening Keil.
#
# Needs: Python with the "ziglang" package (pip install ziglang, or the wheel
# from the offline kit). Python path: $env:BG_PYTHON (default: python).
#
# Usage: powershell -ExecutionPolicy Bypass -File tests\target\build_fw.ps1 [-Mcu f103|f429|all]
# Output: build\fw\battery_guardian_<mcu>.elf/.hex/.bin and a size report.
param([ValidateSet('f103', 'f429', 'all')][string]$Mcu = 'all')
$ErrorActionPreference = 'Stop'
$root = Resolve-Path "$PSScriptRoot\..\.."
$fw = Join-Path $root 'firmware'
$py = if ($env:BG_PYTHON) { $env:BG_PYTHON } else { 'python' }
$out = Join-Path $root 'build\fw'
New-Item -ItemType Directory -Force $out | Out-Null

$common = @("$fw\core\chem.c", "$fw\core\protect.c", "$fw\core\sense.c", "$fw\core\fmt.c",
            "$fw\core\motion.c", "$fw\core\storage.c", "$fw\drivers\bme280.c", "$fw\drivers\mpu6050.c",
            "$fw\app\app.c", "$fw\app\cli.c", "$fw\app\main.c", "$fw\port\common\startup_gcc.c")
$cmsis = "$fw\third_party\cmsis"
$targets = @{
    f103 = @{ cpu = 'cortex_m3'; triple = 'thumb-freestanding-eabi'; def = 'STM32F103xB'
              hal = "$fw\port\stm32f1\hal_stm32f1.c"; ld = "$fw\port\stm32f1\stm32f103c8.ld"
              inc = "$cmsis\Device\ST\STM32F1xx\Include"; flash = 60KB; ram = 20KB }
    f429 = @{ cpu = 'cortex_m4'; triple = 'thumb-freestanding-eabi'; def = 'STM32F429xx'
              hal = "$fw\port\stm32f4\hal_stm32f4.c"; ld = "$fw\port\stm32f4\stm32f429.ld"
              inc = "$cmsis\Device\ST\STM32F4xx\Include"; flash = 768KB; ram = 192KB }
}
$list = if ($Mcu -eq 'all') { @('f103', 'f429') } else { @($Mcu) }
$failed = 0
foreach ($m in $list) {
    $t = $targets[$m]
    $elf = Join-Path $out "battery_guardian_$m.elf"
    $args = @('-m', 'ziglang', 'cc', '-target', $t.triple, "-mcpu=$($t.cpu)", '-mthumb', '-std=c11', '-Os',
              '-ffreestanding', '-fno-builtin', '-ffunction-sections', '-fdata-sections',
              '-Wall', '-Wextra', '-Werror', '-Wno-unused-parameter', "-D$($t.def)",
              "-I$cmsis\Core\Include", "-I$($t.inc)", "-I$fw\core", "-I$fw\hal", "-I$fw\app", "-I$fw\drivers",
              "-I$fw\port\common", "-T$($t.ld)", '-Wl,--gc-sections', '-o', $elf) + $common + @($t.hal)
    $ErrorActionPreference = 'Continue'
    $res = & $py $args 2>&1
    $ErrorActionPreference = 'Stop'
    if ($LASTEXITCODE -ne 0) { Write-Host "FAIL $m"; Write-Host ($res | Out-String); $failed++; continue }
    & $py -m ziglang objcopy -O hex $elf (Join-Path $out "battery_guardian_$m.hex")
    & $py -m ziglang objcopy -O binary $elf (Join-Path $out "battery_guardian_$m.bin")
    & $py "$root\tools\elf_size.py" $elf $t.flash $t.ram
    if ($LASTEXITCODE -ne 0) { $failed++ }
}
if ($failed) { exit 1 }
