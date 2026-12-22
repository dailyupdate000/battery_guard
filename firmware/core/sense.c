/*
 * sense.c -- raw ADC counts -> engineering units (see sense.h).
 *
 * The ADC of both STM32 parts gives 0..4095 for 0..VDDA (12 bit). All maths
 * is done in 64-bit integers where a product can exceed 2^31.
 */
#include "sense.h"
#include "ntc_table.h"

int32_t sense_voltage_mv(uint32_t raw, uint32_t vdiv_x1000, uint32_t gain_ppm)
{
    /* pin voltage (mV) = raw * VREF / 4095; battery = pin * ratio */
    uint64_t v = (uint64_t)raw * ADC_VREF_MV * vdiv_x1000;   /* mV * 1000 * 4095 */
    v = v / ADC_FULL;                                        /* mV * 1000        */
    v = v * gain_ppm / 1000000u;
    return (int32_t)((v + 500u) / 1000u);
}

int32_t sense_current_ma(uint32_t raw, uint32_t offset_raw, uint32_t rshunt_uohm,
                         uint32_t ina_gain, uint32_t gain_ppm)
{
    if (raw <= offset_raw || rshunt_uohm == 0 || ina_gain == 0) return 0;
    /* amplifier output in microvolt */
    uint64_t uv = (uint64_t)(raw - offset_raw) * ADC_VREF_MV * 1000u / ADC_FULL;
    /* I[mA] = Vout[uV] * 1000 / (G * R[uohm]) */
    uint64_t ma = uv * 1000u / ((uint64_t)ina_gain * rshunt_uohm);
    ma = ma * gain_ppm / 1000000u;
    return (int32_t)ma;
}

uint32_t sense_ntc_ohm(uint32_t raw)
{
    if (raw >= ADC_FULL) return 0xFFFFFFFFu;
    return (uint32_t)((uint64_t)NTC_PULLUP_OHM * raw / (ADC_FULL - raw));
}

int16_t sense_ntc_dc(uint32_t raw, uint8_t *st)
{
    /* Limits: raw > 4060 means > 1.16 Mohm (colder than -55 degC for B3950):
     * the wire is broken. raw < 60 means < 150 ohm (hotter than 150 degC):
     * the wire is shorted. Both are faults, never temperatures. */
    if (raw > 4060u) { *st = NTC_OPEN;  return BG_TEMP_NONE; }
    if (raw < 60u)   { *st = NTC_SHORT; return BG_TEMP_NONE; }
    *st = NTC_OK;
    uint32_t r = sense_ntc_ohm(raw);
    if (r >= k_ntc_ohm[0]) return (int16_t)(NTC_T_MIN_C * 10);
    for (int i = 0; i < NTC_POINTS - 1; i++) {
        uint32_t r0 = k_ntc_ohm[i], r1 = k_ntc_ohm[i + 1];
        if (r <= r0 && r > r1) {
            int32_t t0 = (NTC_T_MIN_C + i * NTC_T_STEP_C) * 10;
            int32_t frac = (int32_t)(((uint64_t)(r0 - r) * (NTC_T_STEP_C * 10) + (r0 - r1) / 2) / (r0 - r1));
            return (int16_t)(t0 + frac);
        }
    }
    return (int16_t)((NTC_T_MIN_C + (NTC_POINTS - 1) * NTC_T_STEP_C) * 10);
}

uint16_t sense_water_pm(uint32_t raw)
{
    if (raw > ADC_FULL) raw = ADC_FULL;
    return (uint16_t)((raw * 1000u + ADC_FULL / 2) / ADC_FULL);
}

/* 1000 * ln(k / 100) for k = 1..100 (generated with Python math.log) */
static const int16_t k_ln_pct[100] = {
    -4605, -3912, -3507, -3219, -2996, -2813, -2659, -2526, -2408, -2303,
    -2207, -2120, -2040, -1966, -1897, -1833, -1772, -1715, -1661, -1609,
    -1561, -1514, -1470, -1427, -1386, -1347, -1309, -1273, -1238, -1204,
    -1171, -1139, -1109, -1079, -1050, -1022,  -994,  -968,  -942,  -916,
     -892,  -868,  -844,  -821,  -799,  -777,  -755,  -734,  -713,  -693,
     -673,  -654,  -635,  -616,  -598,  -580,  -562,  -545,  -528,  -511,
     -494,  -478,  -462,  -446,  -431,  -416,  -400,  -386,  -371,  -357,
     -342,  -329,  -315,  -301,  -288,  -274,  -261,  -248,  -236,  -223,
     -211,  -198,  -186,  -174,  -163,  -151,  -139,  -128,  -117,  -105,
      -94,   -83,   -73,   -62,   -51,   -41,   -30,   -20,   -10,     0,
};

int16_t sense_dewpoint_dc(int16_t t_dc, uint16_t rh_pm)
{
    /* Magnus formula (b = 17.62, c = 243.12 degC):
     *   g  = ln(RH) + b*T / (c + T)
     *   Td = c * g / (b - g)
     * g is kept in 1/1000 units, T and c in dC. */
    if (rh_pm < 10)   rh_pm = 10;          /* 1 %RH: below the table */
    if (rh_pm > 1000) rh_pm = 1000;
    uint32_t k = rh_pm / 10u, rem = rh_pm % 10u;       /* percent + tenths */
    int32_t ln = k_ln_pct[k - 1];
    if (k < 100 && rem) ln += ((int32_t)(k_ln_pct[k] - k_ln_pct[k - 1]) * (int32_t)rem) / 10;
    int32_t g = ln + (17620 * (int32_t)t_dc) / (2431 + (int32_t)t_dc);
    return (int16_t)((2431 * g) / (17620 - g));
}

uint32_t isqrt32(uint32_t x)
{
    uint32_t r = 0, bit = 1u << 30;
    while (bit > x) bit >>= 2;
    while (bit) {
        if (x >= r + bit) { x -= r + bit; r = (r >> 1) + bit; }
        else r >>= 1;
        bit >>= 2;
    }
    return r;
}
