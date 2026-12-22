/* fake_hal.c -- hal.h implemented on the PC for tests/host. Flash is RAM,
 * the UART writes into a buffer the tests can search, time is set by tests. */
#include "hal.h"
#include "fake_hal.h"
#include <string.h>

fake_t g_fake;

#define BANK_SIZE 2048u
static uint8_t s_flash[2][BANK_SIZE];

void fake_reset(void)
{
    memset(&g_fake, 0, sizeof g_fake);
}

void fake_flash_wipe(void) { memset(s_flash, 0xFF, sizeof s_flash); }

void     hal_init(void) {}
uint32_t hal_millis(void) { return g_fake.now; }
void     hal_idle(void) {}
void     hal_watchdog_kick(void) {}
void     hal_adc_read(uint16_t raw[ADC_COUNT]) { memcpy(raw, g_fake.adc, sizeof g_fake.adc); }
void     hal_out(int which, bool on) { if (which >= 0 && which < OUT_COUNT) g_fake.out[which] = on; }
bool     hal_button(void) { return g_fake.button; }
uint16_t hal_dip_read(void) { return g_fake.dip; }
uint16_t hal_shock_pulses(void) { uint16_t n = g_fake.shock; g_fake.shock = 0; return n; }
bool     hal_i2c_write(uint8_t a, const uint8_t *d, size_t n) { (void)a; (void)d; (void)n; return false; }
bool     hal_i2c_read_reg(uint8_t a, uint8_t r, uint8_t *d, size_t n) { (void)a; (void)r; (void)d; (void)n; return false; }

void hal_uart_write(const char *s, size_t len)
{
    for (size_t i = 0; i < len; i++) {
        if (g_fake.uart_len < sizeof g_fake.uart - 1) g_fake.uart[g_fake.uart_len++] = s[i];
    }
    g_fake.uart[g_fake.uart_len] = 0;
}
int hal_uart_getc(void) { return -1; }

uint32_t    hal_flash_bank_size(void) { return BANK_SIZE; }
const void *hal_flash_bank_ptr(int bank) { return s_flash[bank & 1]; }
bool hal_flash_erase(int bank)
{
    g_fake.erases++;
    if (g_fake.fail_erase) return false;
    memset(s_flash[bank & 1], 0xFF, BANK_SIZE);
    return true;
}
bool hal_flash_write(int bank, uint32_t off, const void *data, uint32_t len)
{
    if ((len & 3u) || off + len > BANK_SIZE) return false;
    const uint8_t *d = (const uint8_t *)data;
    for (uint32_t i = 0; i < len; i++) {
        if (g_fake.cut_after_bytes && --g_fake.cut_after_bytes == 0) return false;   /* simulated power cut */
        s_flash[bank & 1][off + i] &= d[i];     /* flash can only clear bits */
    }
    return true;
}
const char *hal_board_name(void) { return "PC-test"; }
uint32_t    hal_reset_cause(void) { return 2; }
