/*
 * bg_types.h -- shared types of Battery Guardian (portable, no hardware here).
 *
 * Units used everywhere in the firmware (integers only, no float: the
 * STM32F103 has no FPU and integer code is easy to test bit-exactly on a PC):
 *   voltage      millivolt   (mV)      int32_t
 *   current      milliampere (mA)      int32_t  (charge current, >= 0)
 *   temperature  deci-degree Celsius (dC): 253 = 25.3 degC    int16_t
 *   humidity     per mille RH: 455 = 45.5 %RH                 uint16_t
 *   pressure     pascal (Pa): 101325 = sea level              uint32_t
 *   acceleration milli-g (mg)                                 int32_t
 *   time         millisecond (ms) since power-up              uint32_t
 * See docs/03_firmware_guide.md for the reasons behind each type.
 */
#ifndef BG_TYPES_H
#define BG_TYPES_H

#include <stdint.h>
#include <stdbool.h>

#define BG_FW_VERSION   "1.0.0"
#define BG_TICK_MS      100u        /* protection engine period              */
#define BG_TEMP_NONE    (-32768)    /* "no valid temperature" marker (dC)    */

/* ---------------------------------------------------------------- chemistry */
typedef enum {
    CHEM_LI_ION = 0,    /* Li-ion NMC / NCA / LCO, 4.2 V class               */
    CHEM_LIFEPO4,       /* LiFePO4, 3.6 V class                              */
    CHEM_LEAD_AGM,      /* sealed lead-acid VRLA / AGM                       */
    CHEM_LEAD_FLOODED,  /* flooded ("wet") lead-acid, car / truck battery    */
    CHEM_LEAD_GEL,      /* gel lead-acid                                     */
    CHEM_NIMH,          /* NiMH / NiCd                                       */
    CHEM_LTO,           /* lithium titanate (values NOT verified, see docs)  */
    CHEM_CUSTOM,        /* user values entered over the serial console      */
    CHEM_COUNT
} bg_chem_id_t;

/* chemistry family flags */
#define CHF_LITHIUM   0x01u   /* never float/trickle, deep-discharge danger, shock = danger */
#define CHF_LEAD      0x02u   /* temperature-compensated voltage, float maintenance        */
#define CHF_NIMH      0x04u   /* end of charge by dT/dt and -dV                            */
#define CHF_SPILL     0x08u   /* liquid electrolyte: tilt is dangerous                     */
#define CHF_UNVERIFIED 0x80u  /* numbers not checked against a manufacturer document      */

/* One battery chemistry. All voltages are PER CELL. */
typedef struct {
    const char *name;
    uint8_t  flags;
    uint16_t v_max;          /* hard over-voltage -> DANGER, latched               */
    uint16_t v_full;         /* end-of-charge target, 100 % mode (at 20 degC)      */
    uint16_t v_long;         /* end-of-charge target, long-life mode (at 20 degC)  */
    uint16_t v_restart;      /* restart charge below this after DONE, 100 % mode   */
    uint16_t v_long_restart; /* same, long-life mode                               */
    uint16_t v_float;        /* lead-acid float target (0 = no float)              */
    uint16_t v_float_restart;/* lead-acid: switch charger on again below this      */
    uint16_t v_precharge;    /* below: only small current allowed (lithium)        */
    uint16_t v_deep;         /* below: battery damaged -> DANGER (lithium)         */
    uint16_t v_cutoff;       /* load disconnect (deep-discharge protection)        */
    uint16_t v_reconnect;    /* load reconnect                                     */
    uint16_t v_plaus_min;    /* below: wiring / setting wrong (or cell dead)       */
    uint16_t taper_mv;       /* "near target" window for current-taper end         */
    int16_t  tc_uv;          /* temp. compensation, microvolt per degC per cell    */
    int16_t  t_chg_min;      /* dC: no charging below                              */
    int16_t  t_cold;         /* dC: below this only reduced current                */
    int16_t  t_warm;         /* dC: above this lithium target lowered by warm_dv   */
    int16_t  t_chg_max;      /* dC: no charging above                              */
    int16_t  t_crit;         /* dC: DANGER, latched, even when not charging        */
    int16_t  t_dis_max;      /* dC: load disconnect above                          */
    uint16_t warm_dv;        /* mV per cell subtracted above t_warm                */
    uint16_t c_max_x100;     /* max charge current, C x 100 (50 = 0.5 C)           */
    uint16_t c_cold_x100;    /* max charge current when colder than t_cold         */
    uint16_t c_pre_x100;     /* max current below v_precharge                      */
    uint16_t c_term_x1000;   /* end-of-charge current, C x 1000 (50 = C/20)        */
    uint16_t ah_limit_pct;   /* charge put in > this % of capacity -> DANGER       */
    uint16_t dtdt_done;      /* dC/min that ends a NiMH charge normally (0 = off)  */
    uint16_t dtdt_alarm;     /* dC/min (above ambient) -> DANGER                   */
    uint16_t ndv_mv;         /* NiMH -dV end of charge, mV per cell (0 = off)      */
} bg_chem_t;

/* ------------------------------------------------------------------- faults */
typedef enum { SEV_NONE = 0, SEV_INFO, SEV_HOLD, SEV_FAULT, SEV_DANGER } bg_sev_t;

/* Codes are shown as LED blinks (tens = long, units = short) and on the
 * console. Keep the numbers stable: they are stored in the flash log. */
typedef enum {
    F_NONE = 0,
    F_CONFIG       = 1,   /* FAULT  battery voltage does not fit chemistry x cells    */
    F_UNCAL        = 2,   /* HOLD   not commissioned (calibration missing)            */
    F_NTC1         = 3,   /* FAULT  battery sensor 1 open / short                     */
    F_NTC2         = 4,   /* FAULT  battery sensor 2 lost after it was present        */
    F_CHG_OV       = 5,   /* FAULT  charger voltage too high for this battery         */
    F_COLD         = 6,   /* HOLD   battery too cold to charge                        */
    F_WARM         = 7,   /* HOLD   battery too warm to charge                        */
    F_AMBIENT      = 8,   /* HOLD   enclosure air too hot / too cold                  */
    F_COLD_CURRENT = 9,   /* FAULT  charger too strong for a cold battery             */
    F_OVERCURRENT  = 10,  /* FAULT  charge current above limit                        */
    F_FROZEN       = 11,  /* HOLD   lead-acid may be frozen (cold + discharged)       */
    F_CONDENSATION = 12,  /* INFO   battery colder than dew point + 2 degC            */
    F_HW_CUTOFF    = 13,  /* INFO   switch commanded on but no current (thermostat?)  */
    F_LOW_BATT     = 14,  /* INFO   load disconnected, battery empty                  */
    F_SHOCK_SW     = 15,  /* FAULT  vibration switch triggered (timed)                */
    F_PRESSURE     = 16,  /* FAULT  fast pressure rise in sealed box (timed)          */
    F_PRECHARGE    = 17,  /* FAULT  too much current into an empty lithium battery    */
    F_HOTSPOT      = 18,  /* FAULT  the two battery sensors differ a lot              */
    F_SENSOR_ENV   = 19,  /* INFO   BME280 / MPU-6050 missing or not answering        */
    /* ---- DANGER: latched; the charger stays off until the user clears the
     *      latch (long press) AND the condition is gone. Survives power loss. */
    D_OVERVOLT     = 20,
    D_OVERTEMP     = 21,
    D_DTDT         = 22,  /* battery heats up much faster than the air            */
    D_SHOCK        = 23,  /* strong impact or free fall (accelerometer)           */
    D_TILT         = 24,  /* flooded lead-acid tipped over                        */
    D_WATER        = 25,  /* water in the enclosure                               */
    D_OVERCHARGE   = 26,  /* more charge put in than the battery can hold         */
    D_TIMER        = 27,  /* charge session longer than 24 h                      */
    D_SWITCH_STUCK = 28,  /* current flows although the switch is off             */
    D_REPEAT_OC    = 29,  /* over-current 3 times within one hour                 */
    D_VENT         = 30,  /* pressure rise + temperature rise: cell venting?      */
    D_DEEP         = 31,  /* lithium cell below its deep-discharge voltage        */
    F_COUNT        = 32
} bg_fault_t;

/* ------------------------------------------------------------------ states */
typedef enum {
    ST_IDLE = 0,    /* no charger, or waiting                                  */
    ST_CHARGING,    /* switch on, charge session running                       */
    ST_DONE,        /* full; waiting for voltage to drop below restart level   */
    ST_FLOAT,       /* lead-acid maintenance (switch toggles around float V)   */
    ST_STOPPED      /* any HOLD / FAULT / DANGER keeps the switch off          */
} bg_state_t;

/* NTC sensor status */
typedef enum { NTC_OK = 0, NTC_OPEN, NTC_SHORT } bg_ntc_status_t;

/* --------------------------------------------------------- engine inputs */
typedef struct {
    int32_t  vbat_mv;        /* battery terminal voltage                       */
    int32_t  vchg_mv;        /* charger-side voltage (before the switch)       */
    int32_t  ichg_ma;        /* charge current (0 when the switch is off)      */
    int16_t  t1_dc;          /* battery sensor 1                               */
    int16_t  t2_dc;          /* battery sensor 2                               */
    uint8_t  ntc1, ntc2;     /* bg_ntc_status_t                                */
    bool     env_ok;         /* BME280/BMP280 values valid                     */
    bool     env_has_rh;     /* false for a BMP280 (no humidity)               */
    int16_t  t_amb_dc;       /* enclosure air temperature                      */
    uint16_t rh_pm;          /* relative humidity, per mille                   */
    uint32_t p_pa;           /* air pressure                                   */
    uint16_t water_pm;       /* water sensor: 1000 = dry ... 0 = shorted       */
    bool     accel_ok;       /* MPU-6050 present                               */
    int32_t  accel_peak_mg;  /* max |a| - 1 g since last tick (impact)         */
    uint16_t freefall_ms;    /* longest |a| < 0.3 g run since last tick        */
    int16_t  tilt_deg;       /* angle between "up" at power-on and now         */
    uint16_t shock_pulses;   /* vibration-switch pulses since last tick        */
    bool     btn_short;      /* events since last tick                         */
    bool     btn_long;
} bg_inputs_t;

/* --------------------------------------------------------- engine outputs */
typedef struct {
    bool     chg_en;         /* charger switch                                 */
    bool     load_en;        /* load switch                                    */
    bool     buzzer;         /* buzzer on now                                  */
    bool     led_red;
    bool     led_green;
} bg_outputs_t;

/* ------------------------------------------------------------ user config */
#define CFG_MAGIC  0xB6C0u

typedef struct {
    uint16_t magic;
    uint8_t  chem;           /* bg_chem_id_t (used when DIP cell count is 0)   */
    uint8_t  cells;          /* series cells  (used when DIP cell count is 0)  */
    uint8_t  longlife;       /* 1 = long-life targets (DIP overrides)          */
    uint8_t  commissioned;   /* 1 after "cal v" -- charging refused before     */
    uint8_t  ntc2_mode;      /* 0 = not fitted, 1 = required, 2 = auto         */
    uint8_t  probe_s;        /* 0 = off, else close switch every N*10 s to
                                wake "smart" chargers that need a battery      */
    uint32_t capacity_mah;   /* rated capacity (0 = unknown -> refuse)         */
    uint32_t imax_ma;        /* 0 = from chemistry C-rate, else fixed limit    */
    uint32_t vdiv_x1000;     /* battery divider ratio x1000 (11000 = 1:11)     */
    uint32_t vgain_ppm;      /* calibration factor, 1000000 = 1.0              */
    uint32_t cgain_ppm;      /* charger-side divider calibration               */
    uint32_t igain_ppm;      /* current calibration                            */
    uint32_t rshunt_uohm;    /* shunt resistor, micro-ohm                      */
    uint16_t ina_gain;       /* current amplifier gain (INA180A2 = 50)         */
    uint16_t shock_mg;       /* impact threshold, 0 = off                      */
    uint16_t tilt_deg;       /* tilt threshold (flooded lead-acid)             */
    uint16_t press_pa;       /* pressure-rise threshold per minute, 0 = off    */
    uint16_t water_pm;       /* water threshold (below = wet), 0 = off         */
    uint16_t hotspot_dc;     /* max difference between NTC1 and NTC2           */
    uint8_t  load_cut;       /* bit0 undervoltage, bit1 overtemp, bit2 vent, bit3 water */
    uint8_t  remind_min;     /* muted DANGER alarm chirps every N minutes, 0 = never */
    /* custom chemistry (CHEM_CUSTOM), per cell / dC */
    uint16_t cu_v_full, cu_v_max, cu_v_restart, cu_v_cutoff;
    int16_t  cu_t_min, cu_t_max;
    uint16_t cu_c_max_x100;
    uint16_t pad;
} bg_config_t;

/* --------------------------------------------- statistics (life-span log) */
#define STATS_EVENTS 8
typedef struct {
    uint8_t  code;           /* bg_fault_t                                     */
    uint8_t  pad;
    uint16_t value;          /* e.g. temperature or voltage per cell           */
    uint32_t minute;         /* operating minute when it happened              */
} bg_event_t;

typedef struct {
    uint32_t op_minutes;     /* total powered time                             */
    uint32_t sessions;       /* charge sessions started                        */
    uint32_t completed;      /* sessions that ended normally (DONE)            */
    uint32_t mah_in;         /* total charge put in                            */
    uint32_t min_hot;        /* minutes with battery above 40 degC             */
    uint32_t min_cold;       /* minutes with battery below 0 degC              */
    uint32_t min_full;       /* minutes held at >= 100 % target (ageing)       */
    uint32_t deep_events;    /* times the battery fell below cut-off           */
    int16_t  t_max_dc;       /* hottest battery temperature ever seen          */
    int16_t  t_min_dc;       /* coldest                                        */
    uint32_t latched;        /* bitmask of latched DANGER codes (bit = code-20) */
    uint8_t  fault_count[F_COUNT]; /* saturating counters                      */
    bg_event_t ev[STATS_EVENTS];   /* ring of last events                      */
    uint8_t  ev_head;
    uint8_t  pad[3];
} bg_stats_t;

#endif
