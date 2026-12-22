/* stm32f103c8.ld -- linker script for GCC / clang / zig builds.
 * 64 KB flash: 60 KB code, last 4 KB = settings/statistics (hal_stm32f1.c).
 * 20 KB RAM. */
ENTRY(Reset_Handler)
MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 60K
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 20K
}
_estack = ORIGIN(RAM) + LENGTH(RAM);
_min_stack = 0x800;   /* 2 KB, checked below */

SECTIONS
{
    .isr_vector : { KEEP(*(.isr_vector)) } > FLASH
    .text : { *(.text*) *(.rodata*) . = ALIGN(4); } > FLASH
    .ARM.exidx : { *(.ARM.exidx*) } > FLASH
    _sidata = LOADADDR(.data);
    .data : { . = ALIGN(4); _sdata = .; *(.data*) . = ALIGN(4); _edata = .; } > RAM AT > FLASH
    .bss (NOLOAD) : { . = ALIGN(4); _sbss = .; *(.bss*) *(COMMON) . = ALIGN(4); _ebss = .; } > RAM
    ASSERT(_ebss + _min_stack <= _estack, "RAM: not enough room for a 2 KB stack")
    /DISCARD/ : { *(.ARM.attributes) *(.comment) }
}
