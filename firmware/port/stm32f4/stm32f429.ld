/* stm32f429.ld -- linker script for GCC / clang / zig builds.
 * Code in sectors 0..9 (768 KB); sectors 10 and 11 = settings/statistics
 * (hal_stm32f4.c). Needs a 1 MB or 2 MB part. RAM: the 192 KB of SRAM1-3. */
ENTRY(Reset_Handler)
MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 768K
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 192K
}
_estack = ORIGIN(RAM) + LENGTH(RAM);
_min_stack = 0x1000;

SECTIONS
{
    .isr_vector : { KEEP(*(.isr_vector)) } > FLASH
    .text : { *(.text*) *(.rodata*) . = ALIGN(4); } > FLASH
    .ARM.exidx : { *(.ARM.exidx*) } > FLASH
    _sidata = LOADADDR(.data);
    .data : { . = ALIGN(4); _sdata = .; *(.data*) . = ALIGN(4); _edata = .; } > RAM AT > FLASH
    .bss (NOLOAD) : { . = ALIGN(4); _sbss = .; *(.bss*) *(COMMON) . = ALIGN(4); _ebss = .; } > RAM
    ASSERT(_ebss + _min_stack <= _estack, "RAM: not enough room for the stack")
    /DISCARD/ : { *(.ARM.attributes) *(.comment) }
}
