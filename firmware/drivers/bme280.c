/*
 * bme280.c -- BME280 / BMP280 driver.
 *
 * Settings: normal mode, x1 oversampling for T, P and H, IIR filter 2,
 * 1000 ms standby. That is about 4 uA and a new result every second, which
 * is all the protection engine needs (the air changes slowly). Self-heating
 * at this rate is negligible.
 *
 * The three compensation functions are the integer reference code from the
 * Bosch datasheet (section "Compensation formulas"), unchanged except for the
 * variable names of the calibration words.
 */
#include "bme280.h"
#include "hal.h"

#define REG_CALIB1   0x88   /* 26 bytes: T1..P9, 0xA0 unused, H1 at 0xA1   */
#define REG_ID       0xD0
#define REG_RESET    0xE0
#define REG_CALIB2   0xE1   /* 7 bytes: H2..H6                              */
#define REG_CTRL_HUM 0xF2
#define REG_CTRL_MEAS 0xF4
#define REG_CONFIG   0xF5
#define REG_DATA     0xF7   /* press[3] temp[3] hum[2]                     */

static bool wr(uint8_t addr, uint8_t reg, uint8_t val)
{
    uint8_t b[2] = { reg, val };
    return hal_i2c_write(addr, b, 2);
}

void bme280_parse_calib(bme280_t *d, const uint8_t c[26], const uint8_t h[7])
{
#define U16(i) ((uint16_t)(c[i] | (c[(i) + 1] << 8)))
#define S16(i) ((int16_t)U16(i))
    d->T1 = U16(0);  d->T2 = S16(2);  d->T3 = S16(4);
    d->P1 = U16(6);  d->P2 = S16(8);  d->P3 = S16(10); d->P4 = S16(12);
    d->P5 = S16(14); d->P6 = S16(16); d->P7 = S16(18); d->P8 = S16(20); d->P9 = S16(22);
    d->H1 = c[25];
    d->H2 = (int16_t)(h[0] | (h[1] << 8));
    d->H3 = h[2];
    d->H4 = (int16_t)(((int16_t)(int8_t)h[3] * 16) | (h[4] & 0x0F));
    d->H5 = (int16_t)(((int16_t)(int8_t)h[5] * 16) | (h[4] >> 4));
    d->H6 = (int8_t)h[6];
#undef U16
#undef S16
}

bool bme280_init(bme280_t *d)
{
    static const uint8_t addrs[2] = { 0x76, 0x77 };
    d->addr = 0;
    for (int i = 0; i < 2; i++) {
        uint8_t id = 0;
        if (!hal_i2c_read_reg(addrs[i], REG_ID, &id, 1)) continue;
        if (id != 0x60 && id != 0x58) continue;
        d->addr = addrs[i];
        d->chip_id = id;
        break;
    }
    if (!d->addr) return false;

    uint8_t c1[26], c2[7] = { 0 };
    if (!hal_i2c_read_reg(d->addr, REG_CALIB1, c1, sizeof c1)) { d->addr = 0; return false; }
    if (d->chip_id == 0x60 && !hal_i2c_read_reg(d->addr, REG_CALIB2, c2, sizeof c2)) { d->addr = 0; return false; }
    bme280_parse_calib(d, c1, c2);

    bool ok = true;
    if (d->chip_id == 0x60) ok &= wr(d->addr, REG_CTRL_HUM, 0x01);   /* osrs_h x1 (before ctrl_meas!) */
    ok &= wr(d->addr, REG_CONFIG, (5u << 5) | (1u << 2));              /* t_sb 1000 ms, filter 2      */
    ok &= wr(d->addr, REG_CTRL_MEAS, (1u << 5) | (1u << 2) | 3u);      /* osrs_t x1, osrs_p x1, normal */
    if (!ok) d->addr = 0;
    return ok;
}

int32_t bme280_comp_t(bme280_t *d, int32_t adc_T)
{
    int32_t var1, var2;
    var1 = ((((adc_T >> 3) - ((int32_t)d->T1 << 1))) * ((int32_t)d->T2)) >> 11;
    var2 = (((((adc_T >> 4) - ((int32_t)d->T1)) * ((adc_T >> 4) - ((int32_t)d->T1))) >> 12) *
            ((int32_t)d->T3)) >> 14;
    d->t_fine = var1 + var2;
    return (d->t_fine * 5 + 128) >> 8;
}

uint32_t bme280_comp_p(const bme280_t *d, int32_t adc_P)
{
    int64_t var1, var2, p;
    var1 = ((int64_t)d->t_fine) - 128000;
    var2 = var1 * var1 * (int64_t)d->P6;
    var2 = var2 + ((var1 * (int64_t)d->P5) * 131072);           /* << 17 */
    var2 = var2 + (((int64_t)d->P4) * 34359738368LL);            /* << 35 */
    var1 = ((var1 * var1 * (int64_t)d->P3) >> 8) + ((var1 * (int64_t)d->P2) * 4096); /* << 12 */
    var1 = (((((int64_t)1) << 47) + var1)) * ((int64_t)d->P1) >> 33;
    if (var1 == 0) return 0;                                     /* avoid division by zero */
    p = 1048576 - adc_P;
    p = (((p * 2147483648LL) - var2) * 3125) / var1;             /* p << 31 */
    var1 = (((int64_t)d->P9) * (p >> 13) * (p >> 13)) >> 25;
    var2 = (((int64_t)d->P8) * p) >> 19;
    p = ((p + var1 + var2) >> 8) + (((int64_t)d->P7) << 4);
    return (uint32_t)p;
}

uint32_t bme280_comp_h(const bme280_t *d, int32_t adc_H)
{
    int32_t v = d->t_fine - ((int32_t)76800);
    v = (((((adc_H << 14) - (((int32_t)d->H4) << 20) - (((int32_t)d->H5) * v)) + ((int32_t)16384)) >> 15) *
         (((((((v * ((int32_t)d->H6)) >> 10) * (((v * ((int32_t)d->H3)) >> 11) + ((int32_t)32768))) >> 10) +
            ((int32_t)2097152)) * ((int32_t)d->H2) + 8192) >> 14));
    v = (v - (((((v >> 15) * (v >> 15)) >> 7) * ((int32_t)d->H1)) >> 4));
    v = (v < 0 ? 0 : v);
    v = (v > 419430400 ? 419430400 : v);
    return (uint32_t)(v >> 12);
}

bool bme280_read(bme280_t *d, int16_t *t_dc, uint16_t *rh_pm, uint32_t *p_pa)
{
    if (!d->addr) return false;
    uint8_t b[8];
    if (!hal_i2c_read_reg(d->addr, REG_DATA, b, d->chip_id == 0x60 ? 8 : 6)) return false;
    int32_t adc_p = (int32_t)(((uint32_t)b[0] << 12) | ((uint32_t)b[1] << 4) | (b[2] >> 4));
    int32_t adc_t = (int32_t)(((uint32_t)b[3] << 12) | ((uint32_t)b[4] << 4) | (b[5] >> 4));
    if (adc_t == 0x80000) return false;                 /* "skipped" value: not measured yet */
    int32_t t = bme280_comp_t(d, adc_t);                /* 0.01 degC */
    *t_dc = (int16_t)((t >= 0 ? t + 5 : t - 5) / 10);
    *p_pa = bme280_comp_p(d, adc_p) >> 8;
    *rh_pm = 0;
    if (d->chip_id == 0x60) {
        int32_t adc_h = (int32_t)(((uint32_t)b[6] << 8) | b[7]);
        *rh_pm = (uint16_t)((bme280_comp_h(d, adc_h) * 10u + 512u) / 1024u);
    }
    return true;
}
