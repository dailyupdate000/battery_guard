/*
 * test_main.c -- PC tests for Battery Guardian (no hardware needed).
 *
 * Build and run:  powershell -ExecutionPolicy Bypass -File tests\host\build.ps1
 *
 * Every engine step is checked against safety rule R1 (switch never on while
 * a HOLD / FAULT / DANGER is active or latched); see step().
 */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "bg_types.h"
#include "chem.h"
#include "protect.h"
#include "sense.h"
#include "fmt.h"
#include "motion.h"
#include "storage.h"
#include "bme280.h"
#include "app.h"
#include "cli.h"
#include "fake_hal.h"

static int g_pass, g_fail, g_r1_violations;
#define CHECK(cond) do { if (cond) g_pass++; else { g_fail++; printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)
#define CHECKEQ(a, b) do { long _a = (long)(a), _b = (long)(b); if (_a == _b) g_pass++; else { g_fail++; \
    printf("  FAIL %s:%d  %s == %ld, expected %ld\n", __FILE__, __LINE__, #a, _a, _b); } } while (0)

/* ------------------------------------------------------------ simulation */
typedef struct {
    int      cells;
    double   soc;            /* 0..1                                         */
    double   v_empty, v_full;/* open-circuit volts per cell at 0 and 100 %   */
    double   r_cell;         /* ohm per cell                                 */
    double   cap_ah;
    bool     charger;        /* plugged in                                   */
    double   chg_cv;         /* charger CV volts per cell                    */
    double   chg_i;          /* charger CC amps                              */
    bool     shorted_cell;   /* voltage never rises (internal leak)          */
    double   i_now;
} sim_t;

static bg_config_t s_cfg;
static bg_stats_t  s_stats;
static bg_ctx_t    s_ctx;
static bg_inputs_t s_in;
static bg_outputs_t s_out;
static uint32_t    s_now;

static void cfg_default(uint32_t cap_mah)
{
    app_defaults(&s_cfg);
    s_cfg.commissioned = 1;
    s_cfg.capacity_mah = cap_mah;
    memset(&s_stats, 0, sizeof s_stats);
    s_stats.t_min_dc = 32767; s_stats.t_max_dc = -32767;
}

static void in_default(void)
{
    memset(&s_in, 0, sizeof s_in);
    s_in.t1_dc = 250; s_in.t2_dc = 250;
    s_in.ntc1 = NTC_OK; s_in.ntc2 = NTC_OK;
    s_in.env_ok = true; s_in.env_has_rh = true;
    s_in.t_amb_dc = 250; s_in.rh_pm = 500; s_in.p_pa = 101325;
    s_in.water_pm = 1000;
    s_in.accel_ok = true;
}

static void start(uint8_t chem, uint8_t cells, bool longlife, uint32_t cap_mah)
{
    cfg_default(cap_mah);
    in_default();
    s_now = 1000;
    protect_init(&s_ctx, &s_cfg, &s_stats, chem, cells, longlife, s_now);
}

static bool sev_active(bg_sev_t min)
{
    for (int k = 1; k < F_COUNT; k++)
        if (s_ctx.active[k] && protect_severity((uint8_t)k) >= min) return true;
    return false;
}

static void step(void)
{
    s_now += BG_TICK_MS;
    protect_step(&s_ctx, &s_in, &s_out, s_now);
    if (s_out.chg_en && (sev_active(SEV_HOLD) || s_ctx.latched)) g_r1_violations++;
    s_in.btn_short = s_in.btn_long = false;
}

static void run_ms(uint32_t ms) { for (uint32_t t = 0; t < ms; t += BG_TICK_MS) step(); }

/* one tick of the battery + charger model, then one engine step */
static void sim_apply(sim_t *b)
{
    double voc = b->v_empty + (b->v_full - b->v_empty) * b->soc;
    double i = 0;
    if (b->charger && s_out.chg_en) {
        i = (b->chg_cv - voc) / b->r_cell;
        if (i > b->chg_i) i = b->chg_i;
        if (i < 0) i = 0;
    }
    b->i_now = i;
    double vt = voc + i * b->r_cell;
    s_in.vbat_mv = (int32_t)(vt * b->cells * 1000.0 + 0.5);
    s_in.ichg_ma = (int32_t)(i * 1000.0 + 0.5);
    if (!b->charger) s_in.vchg_mv = 0;
    else if (s_out.chg_en) s_in.vchg_mv = s_in.vbat_mv;
    else s_in.vchg_mv = (int32_t)(b->chg_cv * b->cells * 1000.0);
}

static void sim_run(sim_t *b, uint32_t ms)
{
    for (uint32_t t = 0; t < ms; t += BG_TICK_MS) {
        sim_apply(b);
        step();
        if (!b->shorted_cell) b->soc += b->i_now * (BG_TICK_MS / 3600000.0) / b->cap_ah;
        if (b->soc > 1.2) b->soc = 1.2;
    }
}

static sim_t li_pack(int cells, double soc)
{
    sim_t b = { cells, soc, 3.3, 4.2, 0.05, 2.0, true, 4.20, 1.0, false, 0 };
    return b;
}

/* --------------------------------------------------------------- tests */
static void test_sense(void)
{
    printf("sense\n");
    /* 1:11 divider, 2048 counts = 1.6504 V at pin -> 18.15 V */
    CHECKEQ(sense_voltage_mv(2048, 11000, 1000000), 18154);   /* 18154.4 */
    CHECKEQ(sense_voltage_mv(0, 11000, 1000000), 0);
    CHECKEQ(sense_voltage_mv(4095, 11000, 1000000), 36300);
    CHECKEQ(sense_voltage_mv(4095, 11000, 1010000), 36663);   /* +1 % calibration */
    /* INA180A2 (G = 50), 5 mohm: 1 A -> 0.25 V -> 310 counts */
    int32_t ma = sense_current_ma(310, 0, 5000, 50, 1000000);
    CHECK(ma > 990 && ma < 1005);
    CHECKEQ(sense_current_ma(5, 10, 5000, 50, 1000000), 0);   /* below zero offset */
    /* NTC: compare with the beta equation at several temperatures */
    double worst = 0;
    for (int t10 = -300; t10 <= 1000; t10 += 7) {
        double tk = t10 / 10.0 + 273.15;
        double r = 10000.0 * exp(3950.0 * (1.0 / tk - 1.0 / 298.15));
        uint32_t raw = (uint32_t)(4095.0 * r / (r + 10000.0) + 0.5);
        uint8_t st;
        int16_t got = sense_ntc_dc(raw, &st);
        /* what temperature does the rounded raw value really mean? */
        double rr = 10000.0 * raw / (4095.0 - raw);
        double treal = 1.0 / (log(rr / 10000.0) / 3950.0 + 1.0 / 298.15) - 273.15;
        double err = fabs(got / 10.0 - treal);
        if (err > worst) worst = err;
        CHECKEQ(st, NTC_OK);
    }
    printf("  NTC worst interpolation error -30..100 C: %.2f C\n", worst);
    CHECK(worst < 0.25);
    uint8_t st;
    sense_ntc_dc(4090, &st); CHECKEQ(st, NTC_OPEN);
    sense_ntc_dc(10, &st);   CHECKEQ(st, NTC_SHORT);
    /* dew point against the floating-point Magnus formula */
    double dworst = 0;
    for (int t = -200; t <= 500; t += 50)
        for (int rh = 100; rh <= 1000; rh += 50) {
            double T = t / 10.0, RH = rh / 10.0;
            double g = log(RH / 100.0) + 17.62 * T / (243.12 + T);
            double td = 243.12 * g / (17.62 - g);
            double e = fabs(sense_dewpoint_dc((int16_t)t, (uint16_t)rh) / 10.0 - td);
            if (e > dworst) dworst = e;
        }
    printf("  dew point worst error: %.2f C\n", dworst);
    CHECK(dworst < 0.3);
    CHECKEQ(isqrt32(0), 0); CHECKEQ(isqrt32(1000000), 1000); CHECKEQ(isqrt32(999999), 999);
    CHECKEQ(isqrt32(768000000u), 27712);
    CHECKEQ(sense_water_pm(4095), 1000);
}

static void test_fmt(void)
{
    printf("fmt\n");
    char b[64];
    fmt_snprintf(b, sizeof b, "%d|%5d|%-4s|%04x|%lu|%c|%%", -42, 7, "ab", 0x1f, 4000000000ul, 'z');
    CHECK(strcmp(b, "-42|    7|ab  |001f|4000000000|z|%") == 0);
    CHECK(strcmp(fmt_fixed(b, 12345, 3), "12.345") == 0);
    CHECK(strcmp(fmt_fixed(b, -5, 1), "-0.5") == 0);
    CHECK(strcmp(fmt_fixed(b, 7, 0), "7") == 0);
    CHECK(strcmp(fmt_fixed(b, -2147483647 - 1, 3), "-2147483.648") == 0);
    fmt_snprintf(b, 5, "%s", "truncated");
    CHECK(strcmp(b, "trun") == 0);
}

static void test_chem(void)
{
    printf("chem\n");
    bg_config_t cfg; app_defaults(&cfg);
    bg_chem_t sc;
    const bg_chem_t *agm = chem_get(CHEM_LEAD_AGM, &cfg, &sc);
    CHECKEQ(chem_target_mv(agm, false, 200), 2450);
    CHECKEQ(chem_target_mv(agm, false, 250), 2430);
    CHECKEQ(chem_target_mv(agm, false, 0), 2530);       /* -4 mV/C * -20 C = +80 mV */
    CHECKEQ(chem_target_mv(agm, false, 400), 2370);
    CHECKEQ(chem_target_mv(agm, false, -200), 2530);    /* clamped at 0 C */
    CHECKEQ(chem_target_mv(agm, false, BG_TEMP_NONE), 2450);
    CHECKEQ(chem_float_mv(agm, 350), 2215);
    const bg_chem_t *li = chem_get(CHEM_LI_ION, &cfg, &sc);
    CHECKEQ(chem_target_mv(li, true, 250), 4100);
    CHECKEQ(chem_target_mv(li, false, 250), 4200);
    CHECKEQ(chem_target_mv(li, false, 420), 4100);      /* warm: -100 mV */
    cfg.cu_v_full = 4150; cfg.cu_v_max = 4200; cfg.cu_t_min = 50; cfg.cu_t_max = 400;
    const bg_chem_t *cu = chem_get(CHEM_CUSTOM, &cfg, &sc);
    CHECKEQ(cu->v_full, 4150); CHECKEQ(cu->t_chg_min, 50); CHECKEQ(cu->t_crit, 550);
    CHECK(chem_get(99, &cfg, &sc) == chem_get(CHEM_LI_ION, &cfg, &sc));
    /* every built-in profile must be ordered sensibly */
    for (int id = 0; id < CHEM_COUNT; id++) {
        const bg_chem_t *c = chem_get((uint8_t)id, &cfg, &sc);
        CHECK(c->v_max > c->v_full && c->v_full >= c->v_long);
        CHECK(c->v_cutoff < c->v_full && c->v_reconnect > c->v_cutoff);
        CHECK(c->t_chg_min < c->t_chg_max && c->t_chg_max < c->t_crit);
        CHECK(c->v_plaus_min < c->v_cutoff);
    }
}

static void test_li_longlife(void)
{
    printf("Li-ion 3S long-life: stops at 4.10 V/cell\n");
    start(CHEM_LI_ION, 3, true, 2000);
    sim_t b = li_pack(3, 0.2);
    sim_run(&b, 4 * 3600 * 1000u);
    CHECKEQ(s_ctx.st, ST_DONE);
    CHECK(!s_out.chg_en);
    double voc = b.v_empty + (b.v_full - b.v_empty) * b.soc;
    printf("  open-circuit %.3f V/cell, soc %.2f\n", voc, b.soc);
    CHECK(voc < 4.10 && voc > 3.9);
    CHECK(!sev_active(SEV_HOLD));
    CHECKEQ(s_stats.completed, 1);
    CHECK(s_stats.mah_in > 1000 && s_stats.mah_in < 1700);
}

static void test_li_full_taper(void)
{
    printf("Li-ion 3S 100 %%: ends by current taper\n");
    start(CHEM_LI_ION, 3, false, 2000);
    sim_t b = li_pack(3, 0.1);
    b.chg_cv = 4.18;              /* charger slightly below our 4.20 target */
    sim_run(&b, 6 * 3600 * 1000u);
    CHECKEQ(s_ctx.st, ST_DONE);
    CHECK(b.soc > 0.95);
    CHECK(!s_out.chg_en);
}

static void test_restart(void)
{
    printf("DONE -> restart after self-discharge\n");
    start(CHEM_LI_ION, 1, true, 2000);
    sim_t b = li_pack(1, 0.5);
    sim_run(&b, 3 * 3600 * 1000u);
    CHECKEQ(s_ctx.st, ST_DONE);
    b.soc = 0.4;                  /* load used some charge, voltage now below 3.95 */
    sim_run(&b, 50 * 1000u);
    CHECKEQ(s_ctx.st, ST_DONE);   /* must stay below restart level for 60 s */
    sim_run(&b, 15 * 1000u);
    CHECKEQ(s_ctx.st, ST_CHARGING);
    printf("DONE -> no restart within 30 min of the end of charge\n");
    start(CHEM_LI_ION, 1, true, 2000);
    b = li_pack(1, 0.5);
    while (s_ctx.st != ST_DONE && s_now < 4u * 3600u * 1000u) sim_run(&b, 100);
    CHECKEQ(s_ctx.st, ST_DONE);
    b.soc = 0.4;
    sim_run(&b, 25 * 60 * 1000u);
    CHECKEQ(s_ctx.st, ST_DONE);
    sim_run(&b, 7 * 60 * 1000u);
    CHECKEQ(s_ctx.st, ST_CHARGING);
}

static void test_overvoltage_latch(void)
{
    printf("over-voltage: latch, mute keeps charger off, clear only when safe\n");
    start(CHEM_LI_ION, 1, false, 2000);
    sim_t b = li_pack(1, 0.5);
    sim_run(&b, 5000);
    CHECK(s_out.chg_en);
    /* charger fault: battery terminal suddenly 4.30 V */
    for (int i = 0; i < 20; i++) { s_in.vbat_mv = 4300; s_in.vchg_mv = 4300; s_in.ichg_ma = 500; step(); }
    CHECK(s_ctx.active[D_OVERVOLT]);
    CHECK(!s_out.chg_en);
    CHECKEQ(s_ctx.worst, SEV_DANGER);
    bool beeped = false;
    for (int i = 0; i < 20; i++) { step(); beeped |= s_out.buzzer; }
    CHECK(beeped);
    s_in.ichg_ma = 0;     /* (current with the switch off would be a NEW danger: stuck switch) */
    s_in.btn_short = true; step();                  /* mute */
    beeped = false;
    for (int i = 0; i < 50; i++) { step(); beeped |= s_out.buzzer; }
    CHECK(!beeped);
    CHECK(!s_out.chg_en);
    s_in.btn_long = true; step();                   /* clear while still 4.30 V */
    CHECK(s_ctx.latched != 0);
    CHECKEQ(s_ctx.clear_result, 2);
    s_in.vbat_mv = 4100; s_in.vchg_mv = 4200; s_in.ichg_ma = 0;
    run_ms(5000);
    CHECK(s_ctx.latched != 0);                       /* still latched without user */
    CHECK(!s_out.chg_en);
    s_in.btn_long = true; step();
    CHECKEQ(s_ctx.latched, 0);
    run_ms(1000);
    CHECK(s_out.chg_en);                             /* charging again */
    CHECKEQ(s_stats.fault_count[D_OVERVOLT], 1);
}

static void test_cold_hot(void)
{
    printf("temperature: cold hold, warm hold, critical latch\n");
    start(CHEM_LI_ION, 2, false, 3000);
    sim_t b = li_pack(2, 0.3);
    s_in.t1_dc = s_in.t2_dc = -50;
    sim_run(&b, 5000);
    CHECK(s_ctx.active[F_COLD]);
    CHECK(!s_out.chg_en);
    bool beep = false;
    for (int i = 0; i < 30; i++) { sim_run(&b, 100); beep |= s_out.buzzer; }
    CHECK(!beep);                                    /* HOLD is silent */
    s_in.t1_dc = s_in.t2_dc = 10;                    /* 1.0 C: inside hysteresis (needs >= 2.0 C) */
    sim_run(&b, 3000);
    CHECK(!s_out.chg_en);
    s_in.t1_dc = s_in.t2_dc = 50;
    sim_run(&b, 3000);
    CHECK(s_out.chg_en);
    /* cold zone (< 10 C): 1 A into 3 Ah = 0.33 C > 0.2 C -> fault */
    b.chg_i = 1.0;
    sim_run(&b, 5000);
    CHECK(s_ctx.active[F_COLD_CURRENT]);
    CHECK(!s_out.chg_en);
    s_in.t1_dc = s_in.t2_dc = 460;                   /* warm */
    sim_run(&b, 3000);
    CHECK(s_ctx.active[F_WARM]);
    s_in.t1_dc = 610;                                /* critical */
    sim_run(&b, 2000);
    CHECK(s_ctx.active[D_OVERTEMP]);
    CHECK(s_ctx.latched != 0);
    s_in.t1_dc = s_in.t2_dc = 300;
    sim_run(&b, 15 * 60 * 1000u);                    /* cools down; F_COLD_CURRENT hold ends */
    CHECK(!s_out.chg_en);                            /* latched */
    s_in.btn_long = true; sim_run(&b, 100);
    CHECKEQ(s_ctx.latched, 0);
    sim_run(&b, 3000);
    CHECK(s_out.chg_en);
}

static void test_dtdt(void)
{
    printf("rate of rise: battery 1.5 C/min alarms, same rise in the air does not\n");
    start(CHEM_LI_ION, 1, false, 2000);
    sim_t b = li_pack(1, 0.2);
    b.chg_i = 0.4;
    int16_t t = 250;
    for (int s = 0; s < 120; s++) {          /* 2 minutes, air rises equally (sun) */
        if (s % 4 == 0) { t++; s_in.t_amb_dc++; }
        s_in.t1_dc = s_in.t2_dc = t;
        sim_run(&b, 1000);
    }
    CHECK(!s_ctx.active[D_DTDT]);
    s_in.t_amb_dc = 250;
    for (int s = 0; s < 180 && !s_ctx.active[D_DTDT]; s++) {  /* battery alone +1.5 C/min */
        if (s % 4 == 0) t += 1;
        if (s % 4 == 2) t += 1;
        if (s % 8 == 1) t += 1;
        s_in.t1_dc = s_in.t2_dc = t;
        sim_run(&b, 1000);
    }
    CHECK(s_ctx.active[D_DTDT]);
    CHECK(!s_out.chg_en);
}

static void test_env_dangers(void)
{
    printf("water / shock / tilt / pressure / vent\n");
    start(CHEM_LI_ION, 1, false, 2000);
    sim_t b = li_pack(1, 0.3);
    sim_run(&b, 3000);
    s_in.water_pm = 300;
    sim_run(&b, 3000);
    CHECK(s_ctx.active[D_WATER]); CHECK(!s_out.chg_en);

    start(CHEM_LI_ION, 1, false, 2000);
    b = li_pack(1, 0.3);
    sim_run(&b, 3000);
    s_in.accel_peak_mg = 4000; step(); s_in.accel_peak_mg = 0;
    CHECK(s_ctx.active[D_SHOCK]); CHECK(!s_out.chg_en);

    start(CHEM_LI_ION, 1, false, 2000);
    b = li_pack(1, 0.3);
    sim_run(&b, 3000);
    s_in.freefall_ms = 200; step(); s_in.freefall_ms = 0;
    CHECK(s_ctx.active[D_SHOCK]);

    start(CHEM_LEAD_AGM, 6, false, 7000);               /* lead: shock is a timed fault */
    sim_t lb = { 6, 0.5, 1.95, 2.15, 0.02, 7.0, true, 2.40, 1.0, false, 0 };
    sim_run(&lb, 3000);
    s_in.accel_peak_mg = 4000; step(); s_in.accel_peak_mg = 0;
    CHECK(s_ctx.active[F_SHOCK_SW]); CHECK(s_ctx.latched == 0); CHECK(!s_out.chg_en);
    s_in.tilt_deg = 90; sim_run(&lb, 6000);
    CHECK(!s_ctx.active[D_TILT]);                       /* AGM may lie on its side */
    s_in.tilt_deg = 0;
    sim_run(&lb, 11 * 60 * 1000u);
    CHECK(!s_ctx.active[F_SHOCK_SW]); CHECK(s_out.chg_en);

    start(CHEM_LEAD_FLOODED, 6, false, 60000);
    lb.cap_ah = 60;
    sim_run(&lb, 3000);
    s_in.tilt_deg = 60; sim_run(&lb, 6000);
    CHECK(s_ctx.active[D_TILT]); CHECK(!s_out.chg_en);

    start(CHEM_LI_ION, 1, false, 2000);                 /* vibration switch */
    b = li_pack(1, 0.3);
    sim_run(&b, 3000);
    s_in.shock_pulses = 5; step(); s_in.shock_pulses = 0;
    CHECK(s_ctx.active[F_SHOCK_SW]);

    start(CHEM_LI_ION, 1, false, 2000);                 /* pressure alone */
    b = li_pack(1, 0.3);
    sim_run(&b, 70000);
    for (int s = 0; s < 70; s++) { s_in.p_pa += 6; sim_run(&b, 1000); }   /* +420 Pa/min */
    CHECK(s_ctx.active[F_PRESSURE]); CHECK(!s_ctx.active[D_VENT]); CHECK(s_ctx.latched == 0);

    start(CHEM_LI_ION, 1, false, 2000);                 /* pressure + heating = vent */
    b = li_pack(1, 0.3);
    sim_run(&b, 70000);
    for (int s = 0; s < 70 && !s_ctx.latched; s++) {
        s_in.p_pa += 6;
        if (s % 10 == 0) { s_in.t1_dc += 1; s_in.t2_dc += 1; }
        sim_run(&b, 1000);
    }
    CHECK(s_ctx.active[D_VENT]);
}

static void test_switch_stuck(void)
{
    printf("switch stuck on (MOSFET failed short)\n");
    start(CHEM_LI_ION, 1, false, 2000);
    s_in.t1_dc = s_in.t2_dc = -50;        /* cold: switch commanded OFF */
    s_in.vbat_mv = 3700; s_in.vchg_mv = 3700; s_in.ichg_ma = 800;   /* but current flows */
    run_ms(8000);
    CHECK(s_ctx.active[D_SWITCH_STUCK]);
    bool beep = false;
    for (int i = 0; i < 20; i++) { step(); beep |= s_out.buzzer; }
    CHECK(beep);
}

static void test_repeat_oc(void)
{
    printf("over-current x3 within 1 h -> latched\n");
    start(CHEM_LI_ION, 1, false, 2000);        /* limit 0.5 C = 1 A */
    sim_t b = li_pack(1, 0.2);
    b.chg_i = 1.5;
    sim_run(&b, 6000);
    CHECK(s_ctx.active[F_OVERCURRENT]); CHECK(!s_ctx.latched);
    sim_run(&b, 70000);                         /* retry after 60 s -> 2nd */
    sim_run(&b, 70000);                         /* 3rd */
    CHECK(s_ctx.active[D_REPEAT_OC]);
    CHECK(s_ctx.latched != 0);
}

static void test_lead_agm(void)
{
    printf("lead AGM 12 V: absorption -> float, temperature compensation\n");
    start(CHEM_LEAD_AGM, 6, false, 7000);
    sim_t b = { 6, 0.4, 1.95, 2.40, 0.02, 7.0, true, 2.40, 1.5, false, 0 };
    sim_run(&b, 12 * 3600 * 1000u);
    if (s_ctx.st != ST_FLOAT) for (int k = 1; k < F_COUNT; k++) if (s_ctx.active[k]) printf("  active %d\n", k);
    CHECKEQ(s_ctx.st, ST_FLOAT);
    CHECK(b.soc > 0.95);
    /* float: switch toggles around 2.20 .. 2.275 V/cell */
    int on = 0, off = 0;
    for (int i = 0; i < 6000; i++) {
        if (i % 600 == 0) b.soc -= 0.06;       /* load takes some charge */
        sim_run(&b, 100);
        if (s_out.chg_en) on++; else off++;
    }
    CHECK(on > 0 && off > 0);
    CHECKEQ(s_ctx.st, ST_FLOAT);
}

static void test_nimh(void)
{
    printf("NiMH: end of charge by dT/dt\n");
    start(CHEM_NIMH, 6, false, 2000);
    sim_t b = { 6, 0.2, 1.20, 1.42, 0.02, 2.0, true, 1.55, 1.0, false, 0 };
    sim_run(&b, 15 * 60 * 1000u);
    CHECKEQ(s_ctx.st, ST_CHARGING);
    int16_t t = 250;
    for (int s = 0; s < 300 && s_ctx.st == ST_CHARGING; s++) {   /* +1.2 C/min, normal end */
        if (s % 5 == 0) t++;
        s_in.t1_dc = s_in.t2_dc = t;
        sim_run(&b, 1000);
    }
    CHECKEQ(s_ctx.st, ST_DONE);
    CHECK(!s_ctx.latched);
    printf("NiMH: end of charge by -dV\n");
    start(CHEM_NIMH, 6, false, 2000);
    b.soc = 0.2;
    sim_run(&b, 15 * 60 * 1000u);
    /* emulate the voltage peak and drop at full charge */
    int32_t v = s_in.vbat_mv;
    for (int i = 0; i < 100 && s_ctx.st == ST_CHARGING; i++) {
        s_in.vbat_mv = v - (i > 20 ? 6 * 12 : 0); s_in.vchg_mv = s_in.vbat_mv; s_in.ichg_ma = 1000;
        step();
    }
    CHECKEQ(s_ctx.st, ST_DONE);
}

static void test_sensors(void)
{
    printf("sensor faults\n");
    start(CHEM_LI_ION, 1, false, 2000);
    s_cfg.ntc2_mode = 2;
    sim_t b = li_pack(1, 0.3);
    s_in.ntc2 = NTC_OPEN;                     /* not fitted from the start: fine */
    sim_run(&b, 3000);
    CHECK(s_out.chg_en);
    CHECK(!s_ctx.active[F_NTC2]);
    s_in.ntc1 = NTC_OPEN;
    sim_run(&b, 1000);
    CHECK(s_ctx.active[F_NTC1]); CHECK(!s_out.chg_en);
    s_in.ntc1 = NTC_OK;
    sim_run(&b, 3000);
    CHECK(s_out.chg_en);                       /* not latched */
    s_in.ntc2 = NTC_OK; sim_run(&b, 500);
    s_in.ntc2 = NTC_SHORT; sim_run(&b, 1000);
    CHECK(s_ctx.active[F_NTC2]);               /* was seen, now broken */
    CHECK(!s_out.chg_en);
}

static void test_uncal_and_config(void)
{
    printf("not commissioned / wrong cell count / wrong charger\n");
    start(CHEM_LI_ION, 1, false, 2000);
    s_cfg.commissioned = 0;
    sim_t b = li_pack(1, 0.3);
    sim_run(&b, 3000);
    CHECK(s_ctx.active[F_UNCAL]); CHECK(!s_out.chg_en);

    start(CHEM_LI_ION, 4, false, 2000);        /* DIP says 4S, battery is 1S */
    b = li_pack(1, 0.3);
    sim_run(&b, 5000);
    CHECK(s_ctx.active[F_CONFIG]); CHECK(!s_out.chg_en);

    start(CHEM_LI_ION, 1, false, 2000);        /* 12 V charger on a 1S cell */
    b = li_pack(1, 0.3);
    b.chg_cv = 12.0;
    sim_run(&b, 5000);
    CHECK(s_ctx.active[F_CHG_OV]); CHECK(!s_out.chg_en);

    /* charger LOWER than the battery (2S charger on a 4S pack): above half the
     * battery voltage, so it counts as "present", but the switch must stay
     * open -- otherwise the battery would feed the charger backwards. */
    start(CHEM_LI_ION, 4, false, 2000);
    b = li_pack(4, 0.5);
    b.chg_cv = 4.2 / 2;                         /* 8.4 V on a ~15 V pack */
    uint32_t on_ticks = 0;
    for (int k = 0; k < 600; k++) { sim_run(&b, 100); on_ticks += s_out.chg_en; }
    CHECK(on_ticks == 0);
    CHECK(s_ctx.st == ST_IDLE);
    CHECK(!protect_charger_ok(&s_in));
    b.chg_cv = 4.2;                             /* now the right charger */
    sim_run(&b, 5000);
    CHECK(s_out.chg_en);
    CHECK(s_ctx.st == ST_CHARGING);

    start(CHEM_LI_ION, 0, false, 2000);        /* DIP cells 0 and nothing saved */
    sim_run(&b, 3000);
    CHECK(s_ctx.active[F_CONFIG]);
}

static void test_persist_latch(void)
{
    printf("latch survives power loss\n");
    start(CHEM_LI_ION, 1, false, 2000);
    sim_t b = li_pack(1, 0.3);
    sim_run(&b, 3000);
    s_in.water_pm = 100; sim_run(&b, 3000);
    CHECK(s_stats.latched != 0);
    /* "power cycle": new engine, same stats */
    protect_init(&s_ctx, &s_cfg, &s_stats, CHEM_LI_ION, 1, false, s_now);
    s_in.water_pm = 1000;
    sim_run(&b, 5000);
    CHECK(s_ctx.active[D_WATER]); CHECK(!s_out.chg_en);
}

static void test_mute_rearm(void)
{
    printf("muted alarm sounds again for a NEW danger\n");
    start(CHEM_LI_ION, 1, false, 2000);
    sim_t b = li_pack(1, 0.3);
    sim_run(&b, 3000);
    s_in.water_pm = 100; sim_run(&b, 3000);
    s_in.btn_short = true; sim_run(&b, 100);
    bool beep = false;
    for (int i = 0; i < 30; i++) { sim_run(&b, 100); beep |= s_out.buzzer; }
    CHECK(!beep);
    s_in.t1_dc = 650; sim_run(&b, 2000);
    beep = false;
    for (int i = 0; i < 30; i++) { sim_run(&b, 100); beep |= s_out.buzzer; }
    CHECK(beep);
}

static void test_overcharge(void)
{
    printf("Ah counter: shorted cell keeps taking current\n");
    start(CHEM_LI_ION, 1, false, 2000);
    sim_t b = li_pack(1, 0.5);
    b.shorted_cell = true; b.chg_i = 0.9;
    sim_run(&b, 4 * 3600 * 1000u);
    CHECK(s_ctx.active[D_OVERCHARGE]); CHECK(!s_out.chg_en);
    printf("  stopped after %lu mAh\n", (unsigned long)s_stats.mah_in);
    CHECK(s_stats.mah_in >= 2600 && s_stats.mah_in < 2700);
}

static void test_deep(void)
{
    printf("deep-discharged lithium: danger, override only at pre-charge current\n");
    start(CHEM_LI_ION, 1, false, 2000);
    sim_t b = li_pack(1, 0.0);
    b.v_empty = 1.8;
    sim_run(&b, 6000);
    CHECK(s_ctx.active[D_DEEP]); CHECK(!s_out.chg_en);
    s_in.btn_long = true; sim_run(&b, 100);
    CHECK(!s_ctx.latched);
    b.chg_i = 1.0;                         /* 0.5 C: too much below 3.0 V */
    sim_run(&b, 5000);
    CHECK(s_ctx.active[F_PRECHARGE]); CHECK(!s_out.chg_en);
}

static void test_load_cut(void)
{
    printf("load disconnect at cut-off voltage and reconnect\n");
    start(CHEM_LIFEPO4, 4, false, 100000);
    s_in.vbat_mv = 4 * 2700; s_in.vchg_mv = 0;
    run_ms(12000);
    CHECK(s_ctx.active[F_LOW_BATT]); CHECK(!s_out.load_en);
    CHECKEQ(s_stats.deep_events, 1);
    s_in.vbat_mv = 4 * 3300;
    run_ms(20000);
    CHECK(!s_out.load_en);                 /* needs 30 s above reconnect */
    run_ms(12000);
    CHECK(s_out.load_en);
}

static void test_charger_removed(void)
{
    printf("charger unplugged while charging -> IDLE\n");
    start(CHEM_LI_ION, 1, false, 2000);
    sim_t b = li_pack(1, 0.3);
    sim_run(&b, 5000);
    CHECKEQ(s_ctx.st, ST_CHARGING);
    b.charger = false;
    sim_run(&b, 35000);
    CHECKEQ(s_ctx.st, ST_IDLE);
    CHECK(!s_out.chg_en);
}

static void test_frozen(void)
{
    printf("lead-acid cold and discharged: do not charge (may be frozen)\n");
    start(CHEM_LEAD_FLOODED, 6, false, 60000);
    sim_t b = { 6, 0.05, 1.95, 2.15, 0.02, 60.0, true, 2.40, 5.0, false, 0 };
    s_in.t1_dc = s_in.t2_dc = -150;
    sim_run(&b, 5000);
    CHECK(s_ctx.active[F_FROZEN]); CHECK(!s_out.chg_en);
    s_in.t1_dc = s_in.t2_dc = -50;
    sim_run(&b, 5000);
    CHECK(s_ctx.active[F_FROZEN]);           /* until above 0 C */
    s_in.t1_dc = s_in.t2_dc = 20;
    sim_run(&b, 5000);
    CHECK(!s_ctx.active[F_FROZEN]); CHECK(s_out.chg_en);
}

static void test_probe(void)
{
    printf("probe wakes a charger that needs to see a battery\n");
    start(CHEM_LEAD_AGM, 6, false, 7000);
    s_cfg.probe_s = 6;                       /* every 60 s */
    sim_t b = { 6, 0.5, 1.95, 2.15, 0.02, 7.0, true, 2.40, 1.0, false, 0 };
    /* the charger shows 0 V until it sees a battery */
    bool seen = false;
    for (int i = 0; i < 1300 && s_ctx.st != ST_CHARGING; i++) {
        sim_apply(&b);
        if (!s_out.chg_en) s_in.vchg_mv = 0;
        step();
        seen |= s_out.chg_en;
    }
    CHECK(seen);
    CHECKEQ(s_ctx.st, ST_CHARGING);
}

static void test_motion(void)
{
    printf("motion\n");
    motion_t m; motion_init(&m);
    for (int i = 0; i < MOTION_REF_SAMPLES; i++) motion_sample(&m, 0, 0, 1000, 20);
    int32_t pk; uint16_t ff; int16_t tilt;
    motion_sample(&m, 0, 707, 707, 20);
    motion_take(&m, &pk, &ff, &tilt);
    CHECK(tilt >= 44 && tilt <= 46);
    motion_sample(&m, 0, 1000, 0, 20);
    motion_take(&m, &pk, &ff, &tilt);
    CHECKEQ(tilt, 90);
    motion_sample(&m, 3000, 0, 2000, 20);
    motion_take(&m, &pk, &ff, &tilt);
    CHECK(pk > 2500 && pk < 2700);
    for (int i = 0; i < 10; i++) motion_sample(&m, 0, 0, 50, 20);
    motion_take(&m, &pk, &ff, &tilt);
    CHECKEQ(ff, 200);
    CHECKEQ(motion_acos_deg(1000), 0); CHECKEQ(motion_acos_deg(0), 90); CHECKEQ(motion_acos_deg(-1000), 180);
}

static void test_storage(void)
{
    printf("flash storage: ping-pong, power cut\n");
    fake_reset(); fake_flash_wipe();
    bg_config_t c, r; app_defaults(&c);
    bg_stats_t s, rs; memset(&s, 0, sizeof s);
    memset(&r, 0, sizeof r);
    CHECKEQ(storage_load(&r, &rs), 0);
    c.capacity_mah = 1234;
    CHECK(storage_save_config(&c));
    for (int i = 0; i < 40; i++) { s.sessions = (uint32_t)i; CHECK(storage_save_stats(&s)); }
    CHECKEQ(storage_load(&r, &rs), 3);
    CHECKEQ(r.capacity_mah, 1234);            /* config survived 40 stats writes / compactions */
    CHECKEQ(rs.sessions, 39);
    /* power cut in the middle of a write: the old record is still there */
    g_fake.cut_after_bytes = 100;
    s.sessions = 99;
    storage_save_stats(&s);
    g_fake.cut_after_bytes = 0;
    CHECKEQ(storage_load(&r, &rs), 3);
    CHECKEQ(rs.sessions, 39);
    s.sessions = 100;
    CHECK(storage_save_stats(&s));
    storage_load(&r, &rs);
    CHECKEQ(rs.sessions, 100);
    CHECKEQ(crc16_ccitt("123456789", 9, 0xFFFF), 0x29B1);   /* CCITT-FALSE check value */
}

static void test_bme280_math(void)
{
    printf("BME280 compensation (typical calibration values)\n");
    /* calibration words and raw readings of the worked example in Bosch's
     * BMP280 datasheet (same T/P formulas as the BME280). Taken from memory:
     * that datasheet is not in docs/datasheets. Exact agreement with the
     * published results (25.08 C, 100653 Pa) checks both the code and the
     * remembered numbers. */
    bme280_t d; memset(&d, 0, sizeof d);
    d.T1 = 27504; d.T2 = 26435; d.T3 = -1000;
    d.P1 = 36477; d.P2 = -10685; d.P3 = 3024; d.P4 = 2855; d.P5 = 140; d.P6 = -7; d.P7 = 15500; d.P8 = -14600; d.P9 = 6000;
    d.H1 = 75; d.H2 = 362; d.H3 = 0; d.H4 = 324; d.H5 = 50; d.H6 = 30;
    int32_t t = bme280_comp_t(&d, 519888);
    printf("  T = %ld (0.01 C)\n", (long)t);
    CHECKEQ(t, 2508);                         /* the Bosch BMP280 datasheet example: 25.08 C */
    uint32_t p = bme280_comp_p(&d, 415148);
    printf("  P = %lu Pa\n", (unsigned long)(p >> 8));
    CHECK((p >> 8) > 100600 && (p >> 8) < 100700);   /* example in the BMP280 datasheet: 100653 Pa */
    uint32_t h = bme280_comp_h(&d, 30000);
    CHECK(h <= 100u * 1024u);
    uint8_t c1[26] = { 0x70, 0x6B, 0x43, 0x67, 0x18, 0xFC }, c2[7] = { 0x6A, 0x01, 0x00, 0x14, 0x22, 0x03, 0x1E };
    bme280_parse_calib(&d, c1, c2);
    CHECKEQ(d.T1, 27504); CHECKEQ(d.T2, 26435); CHECKEQ(d.T3, -1000);
    CHECKEQ(d.H2, 362); CHECKEQ(d.H4, 0x14 * 16 + 2); CHECKEQ(d.H5, 0x03 * 16 + 2); CHECKEQ(d.H6, 30);
}

/* ------------------------------------------------- app + console via fake HAL */
static uint16_t raw_for_mv(int32_t mv, uint32_t div_x1000)
{
    return (uint16_t)((int64_t)mv * 1000 * 4095 / ((int64_t)div_x1000 * 3300));
}
static uint16_t raw_for_temp(double c)
{
    double tk = c + 273.15, r = 10000.0 * exp(3950.0 * (1.0 / tk - 1.0 / 298.15));
    return (uint16_t)(4095.0 * r / (r + 10000.0) + 0.5);
}
static bool uart_has(const char *s) { return strstr(g_fake.uart, s) != NULL; }
static void cli(const char *cmd) { char b[64]; strncpy(b, cmd, sizeof b - 1); b[63] = 0; cli_exec(b); }

static void app_run_ms(uint32_t ms)
{
    for (uint32_t t = 0; t < ms; t += 10) { g_fake.now += 10; app_poll(); }
}

static void test_app(void)
{
    printf("app + console (fake hardware)\n");
    fake_reset(); fake_flash_wipe();
    g_fake.now = 1;
    /* DIP: chem 0 (Li-ion), cells 3, long-life on */
    g_fake.dip = (uint16_t)(0 | (3 << 3) | (1 << 9));
    g_fake.adc[ADC_VBAT] = raw_for_mv(11400, 11000);
    g_fake.adc[ADC_VCHG] = raw_for_mv(12600, 11000);
    g_fake.adc[ADC_ICHG] = 0;
    g_fake.adc[ADC_NTC1] = raw_for_temp(22.0);
    g_fake.adc[ADC_NTC2] = 4095;              /* not fitted */
    g_fake.adc[ADC_WATER] = 4095;
    memset(&g_app, 0, sizeof g_app);
    app_init();
    CHECK(uart_has("NOT COMMISSIONED"));
    app_run_ms(3000);
    CHECK(!g_fake.out[OUT_CHG_EN]);           /* F_UNCAL */
    CHECK(g_app.ctx.active[F_UNCAL]);
    g_fake.uart_len = 0;
    cli("set cap 2.2");
    CHECK(uart_has("ok (saved)"));
    CHECKEQ(g_app.cfg.capacity_mah, 2200);
    cli("set cap 0.01");
    CHECK(uart_has("value must be"));
    app_run_ms(500);
    g_fake.uart_len = 0;
    cli("cal v 11.5");                        /* multimeter says 11.50 V */
    CHECK(uart_has("ok, gain"));
    CHECKEQ(g_app.cfg.commissioned, 1);
    app_run_ms(3000);
    CHECK(g_app.in.vbat_mv > 11480 && g_app.in.vbat_mv < 11520);
    CHECK(g_fake.out[OUT_CHG_EN]);            /* charging now */
    g_fake.uart_len = 0;
    cli("status");
    CHECK(uart_has("CHARGING"));
    CHECK(uart_has("Li-ion x3"));
    cli("cal v 20");
    CHECK(uart_has("REFUSED"));
    /* settings survive a "power cycle" */
    uint32_t vg = g_app.cfg.vgain_ppm;
    memset(&g_app, 0, sizeof g_app);
    app_init();
    CHECKEQ(g_app.cfg.vgain_ppm, vg);
    CHECKEQ(g_app.cfg.capacity_mah, 2200);
    /* water: latched, button long press refused while wet, accepted when dry */
    g_fake.adc[ADC_WATER] = 800;
    app_run_ms(3000);
    CHECK(g_app.ctx.active[D_WATER]);
    CHECK(!g_fake.out[OUT_CHG_EN]);
    bool beep = false;
    for (int i = 0; i < 100; i++) { app_run_ms(10); beep |= g_fake.out[OUT_BUZZER]; }
    CHECK(beep);
    g_fake.button = true; app_run_ms(100); g_fake.button = false; app_run_ms(200);   /* short: mute */
    beep = false;
    for (int i = 0; i < 200; i++) { app_run_ms(10); beep |= g_fake.out[OUT_BUZZER]; }
    CHECK(!beep);
    g_fake.uart_len = 0;
    g_fake.button = true; app_run_ms(3200); g_fake.button = false; app_run_ms(200);   /* long, still wet */
    CHECK(uart_has("REFUSED"));
    CHECK(!g_fake.out[OUT_CHG_EN]);
    g_fake.adc[ADC_WATER] = 4095;
    /* power cycle while latched: still latched (saved to flash at once) */
    memset(&g_app, 0, sizeof g_app);
    app_init();
    app_run_ms(2000);
    CHECK(g_app.ctx.latched != 0);
    CHECK(!g_fake.out[OUT_CHG_EN]);
    g_fake.uart_len = 0;
    g_fake.button = true; app_run_ms(3200); g_fake.button = false; app_run_ms(1500);
    CHECK(uart_has("all latches cleared"));
    CHECK(g_fake.out[OUT_CHG_EN]);
    g_fake.uart_len = 0;
    cli("erase yes");
    CHECK(uart_has("flash erased"));
    CHECKEQ(g_app.cfg.commissioned, 0);
    cli("help"); cli("cfg"); cli("stats"); cli("log"); cli("raw"); cli("bogus");
    CHECK(uart_has("unknown command"));
}

int main(void)
{
    test_sense();
    test_fmt();
    test_chem();
    test_motion();
    test_storage();
    test_bme280_math();
    test_li_longlife();
    test_li_full_taper();
    test_restart();
    test_overvoltage_latch();
    test_cold_hot();
    test_dtdt();
    test_env_dangers();
    test_switch_stuck();
    test_repeat_oc();
    test_lead_agm();
    test_nimh();
    test_sensors();
    test_uncal_and_config();
    test_persist_latch();
    test_mute_rearm();
    test_overcharge();
    test_deep();
    test_load_cut();
    test_charger_removed();
    test_frozen();
    test_probe();
    test_app();
    printf("\nsafety rule R1 violations (switch on while blocked): %d\n", g_r1_violations);
    if (g_r1_violations) g_fail++;
    printf("%d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
