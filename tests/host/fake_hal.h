#ifndef FAKE_HAL_H
#define FAKE_HAL_H
#include <stdint.h>
#include <stdbool.h>
#include "hal.h"

typedef struct {
    uint32_t now;
    uint16_t adc[ADC_COUNT];
    bool     out[OUT_COUNT];
    bool     button;
    uint16_t dip;
    uint16_t shock;
    char     uart[8192];
    uint32_t uart_len;
    uint32_t erases;
    bool     fail_erase;
    uint32_t cut_after_bytes;
} fake_t;

extern fake_t g_fake;
void fake_reset(void);
void fake_flash_wipe(void);

#endif
