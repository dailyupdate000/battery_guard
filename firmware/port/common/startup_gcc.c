/*
 * startup_gcc.c -- reset handler and vector table for GCC / clang / zig
 * builds (tests/target/build_fw.ps1, Makefile). Keil uses ST's assembler
 * startup files instead (the startup_stm32*.s files in third_party/cmsis/Device/ST).
 *
 * Only the interrupts the firmware uses get their own handler; every other
 * vector points to Default_Handler, which stops in a loop: the watchdog then
 * resets the MCU, and hal_init() switches the charger OFF first thing.
 * IRQ numbers are the same on STM32F103 and STM32F429:
 *   EXTI9_5 = 23, USART1 = 37 (RM0008 Table 63, RM0090 Table 63).
 */
#include <stdint.h>

extern uint32_t _estack, _sidata, _sdata, _edata, _sbss, _ebss;
extern int main(void);
void SystemInit(void);

void Reset_Handler(void);
void Default_Handler(void) { for (;;) {} }
void NMI_Handler(void)        __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void)  __attribute__((weak, alias("Default_Handler")));
void MemManage_Handler(void)  __attribute__((weak, alias("Default_Handler")));
void BusFault_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void UsageFault_Handler(void) __attribute__((weak, alias("Default_Handler")));
void SVC_Handler(void)        __attribute__((weak, alias("Default_Handler")));
void DebugMon_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void PendSV_Handler(void)     __attribute__((weak, alias("Default_Handler")));
void SysTick_Handler(void)    __attribute__((weak, alias("Default_Handler")));
void EXTI9_5_IRQHandler(void) __attribute__((weak, alias("Default_Handler")));
void USART1_IRQHandler(void)  __attribute__((weak, alias("Default_Handler")));

#define N_IRQ 91   /* STM32F429 has 91; the F103 uses the first 60 */
typedef void (*vec_t)(void);

__attribute__((section(".isr_vector"), used))
const vec_t g_vectors[16 + N_IRQ] = {
    [0]  = (vec_t)&_estack,
    [1]  = Reset_Handler,
    [2]  = NMI_Handler,
    [3]  = HardFault_Handler,
    [4]  = MemManage_Handler,
    [5]  = BusFault_Handler,
    [6]  = UsageFault_Handler,
    [11] = SVC_Handler,
    [12] = DebugMon_Handler,
    [14] = PendSV_Handler,
    [15] = SysTick_Handler,
    [16 + 0 ... 16 + 22]       = Default_Handler,
    [16 + 23]                  = EXTI9_5_IRQHandler,
    [16 + 24 ... 16 + 36]      = Default_Handler,
    [16 + 37]                  = USART1_IRQHandler,
    [16 + 38 ... 16 + N_IRQ - 1] = Default_Handler,
};

void Reset_Handler(void)
{
    uint32_t *src = &_sidata, *dst = &_sdata;
    while (dst < &_edata) *dst++ = *src++;          /* initialised data: flash -> RAM */
    for (dst = &_sbss; dst < &_ebss;) *dst++ = 0;   /* zero-initialised data          */
    SystemInit();
    main();
    for (;;) {}
}

/* The compiler may turn struct copies / loops into memcpy / memset calls. */
void *memcpy(void *d, const void *s, unsigned int n)
{
    uint8_t *dd = (uint8_t *)d; const uint8_t *ss = (const uint8_t *)s;
    while (n--) *dd++ = *ss++;
    return d;
}
void *memset(void *d, int v, unsigned int n)
{
    uint8_t *dd = (uint8_t *)d;
    while (n--) *dd++ = (uint8_t)v;
    return d;
}
