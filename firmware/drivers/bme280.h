/* bme280.h -- Bosch BME280 (temperature, humidity, pressure) and BMP280
 * (no humidity) over I2C. Register map and compensation code: Bosch
 * BST-BME280-DS002, copy in docs/datasheets/BME280_datasheet.pdf. */
#ifndef BME280_H
#define BME280_H
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint8_t  addr;           /* 0x76 or 0x77, 0 = not found */
    uint8_t  chip_id;        /* 0x60 BME280, 0x58 BMP280    */
    uint16_t T1; int16_t T2, T3;
    uint16_t P1; int16_t P2, P3, P4, P5, P6, P7, P8, P9;
    uint8_t  H1, H3; int16_t H2, H4, H5; int8_t H6;
    int32_t  t_fine;
} bme280_t;

bool bme280_init(bme280_t *d);                     /* probes 0x76 then 0x77 */
/* t: dC, rh: per mille (0 for BMP280), p: Pa. false on bus error. */
bool bme280_read(bme280_t *d, int16_t *t_dc, uint16_t *rh_pm, uint32_t *p_pa);

/* pure compensation (Bosch reference integer code), exposed for tests */
int32_t  bme280_comp_t(bme280_t *d, int32_t adc_t);   /* 0.01 degC, sets t_fine */
uint32_t bme280_comp_p(const bme280_t *d, int32_t adc_p); /* Pa * 256 */
uint32_t bme280_comp_h(const bme280_t *d, int32_t adc_h); /* %RH * 1024 */
void     bme280_parse_calib(bme280_t *d, const uint8_t c1[26], const uint8_t c2[7]);

#endif
