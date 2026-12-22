/*
 * hal.h -- the only interface between portable code and the microcontroller.
 *
 * Implemented by:
 *   firmware/port/stm32f1/hal_stm32f1.c   STM32F103C8 (Blue Pill)  -- main target
 *   firmware/port/stm32f4/hal_stm32f4.c   STM32F429                -- second target
 *   tests/host/fake_hal.c                 PC simulation for the tests
 *
 * Porting to another MCU = implementing these functions (docs/03_firmware_guide.md).
 * Pin assignment: docs/04_hardware_guide.md and port/<mcu>/board.h.
 */
#ifndef HAL_H
#define HAL_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* ADC channels, in this order (12-bit raw values, averaged by the HAL) */
enum { ADC_VBAT = 0, ADC_VCHG, ADC_ICHG, ADC_NTC1, ADC_NTC2, ADC_WATER, ADC_COUNT };

/* digital outputs */
enum { OUT_CHG_EN = 0, OUT_LOAD_EN, OUT_BUZZER, OUT_LED_RED, OUT_LED_GREEN, OUT_LED_HEART, OUT_COUNT };

void     hal_init(void);                  /* clocks, GPIO (outputs OFF), ADC, UART, I2C, SysTick, IWDG */
uint32_t hal_millis(void);                /* ms since power-up, wraps after 49 days  */
void     hal_idle(void);                  /* sleep until the next interrupt (WFI)    */
void     hal_watchdog_kick(void);

void     hal_adc_read(uint16_t raw[ADC_COUNT]);   /* 16x oversampled, 0..4095 */
void     hal_out(int which, bool on);

bool     hal_button(void);                /* true while pressed                    */
uint16_t hal_dip_read(void);              /* 10 bits, bit = 1 when switch is ON    */
uint16_t hal_shock_pulses(void);          /* vibration-switch edges since last call */

/* I2C master, 7-bit address. Return true on success (ACK + no bus error). */
bool     hal_i2c_write(uint8_t addr, const uint8_t *data, size_t len);
bool     hal_i2c_read_reg(uint8_t addr, uint8_t reg, uint8_t *data, size_t len);

/* UART console (115200 8N1). Write blocks; read returns -1 when empty. */
void     hal_uart_write(const char *s, size_t len);
int      hal_uart_getc(void);

/* Flash storage: two banks of equal size for the ping-pong record store.
 * hal_flash_write: len multiple of 4, target must be erased. */
uint32_t    hal_flash_bank_size(void);
const void *hal_flash_bank_ptr(int bank);
bool        hal_flash_erase(int bank);
bool        hal_flash_write(int bank, uint32_t offset, const void *data, uint32_t len);

/* "BG-F103", "BG-F429" ... for the console banner */
const char *hal_board_name(void);
uint32_t    hal_reset_cause(void);        /* bit0 watchdog, bit1 power-on, bit2 pin, bit3 brown-out */

#endif
