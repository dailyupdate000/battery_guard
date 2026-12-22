/* sense.h -- convert raw 12-bit ADC readings into engineering units.
 * Pure functions: tested on the PC (tests/host). */
#ifndef SENSE_H
#define SENSE_H
#include "bg_types.h"

#define ADC_FULL      4095u
#define ADC_VREF_MV   3300u      /* VDDA of the board (3.3 V regulator)          */
#define NTC_PULLUP_OHM 10000u    /* fixed resistor from VDDA to the NTC node     */
#define WATER_PULLUP_OHM 1000000u/* fixed resistor from VDDA to the water probe  */

/* Battery / charger voltage: raw -> mV through divider ratio and calibration. */
int32_t sense_voltage_mv(uint32_t raw, uint32_t vdiv_x1000, uint32_t gain_ppm);

/* Charge current from the shunt amplifier (INA180: Vout = G * Ishunt * Rshunt).
 * offset_raw is the reading with zero current (measured at start-up). */
int32_t sense_current_ma(uint32_t raw, uint32_t offset_raw, uint32_t rshunt_uohm,
                         uint32_t ina_gain, uint32_t gain_ppm);

/* NTC (to ground, NTC_PULLUP_OHM to VDDA): raw -> dC; *st = NTC_OK/OPEN/SHORT. */
int16_t sense_ntc_dc(uint32_t raw, uint8_t *st);

/* Resistance of the NTC for a raw reading (ohm), for the console. */
uint32_t sense_ntc_ohm(uint32_t raw);

/* Water probe: raw -> per mille of full scale (1000 = dry / open). */
uint16_t sense_water_pm(uint32_t raw);

/* Dew point in dC from air temperature (dC) and RH (per mille).
 * Magnus formula, integer version with a table for ln(RH); error < 0.3 degC
 * for -20..50 degC and 10..100 %RH (see tests). */
int16_t sense_dewpoint_dc(int16_t t_dc, uint16_t rh_pm);

/* Integer square root (for accelerometer vector length). */
uint32_t isqrt32(uint32_t x);

#endif
