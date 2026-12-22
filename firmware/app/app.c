/*
 * app.c -- main loop: reads sensors, runs the protection engine, drives the
 * outputs, saves statistics, serves the console.
 *
 * Timing (all from hal_millis(), no RTOS):
 *   every  20 ms  accelerometer sample, button
 *   every 100 ms  ADC, protection engine, outputs
 *   every   1 s   BME280 air sensor
 *   always        console characters, watchdog, sleep until next interrupt
 */
#include "app.h"
#include "hal.h"
#include "sense.h"
#include "storage.h"
#include "cli.h"
#include "fmt.h"

app_t g_app;

#define SAVE_MIN_MS    (10u * 60000u)       /* ordinary statistics: at most every 10 min */
#define SAVE_MAX_MS    (6u * 3600000u)      /* ... and at least every 6 h              */
#define LONG_PRESS_MS  3000u

void app_defaults(bg_config_t *c)
{
    uint8_t *p = (uint8_t *)c;
    for (unsigned i = 0; i < sizeof *c; i++) p[i] = 0;
    c->magic = CFG_MAGIC;
    c->chem = CHEM_LI_ION;
    c->cells = 0;               /* 0 = not set: DIP switch must be used   */
    c->longlife = 1;
    c->commissioned = 0;        /* charging refused until "cal v"         */
    c->ntc2_mode = 2;           /* auto                                   */
    c->probe_s = 0;
    c->capacity_mah = 0;
    c->imax_ma = 0;
    c->vdiv_x1000 = 11000;      /* 100 k / 10 k divider (docs/04)         */
    c->vgain_ppm = c->cgain_ppm = c->igain_ppm = 1000000u;
    c->rshunt_uohm = 5000;      /* 5 milliohm                             */
    c->ina_gain = 50;           /* INA180A2                               */
    c->shock_mg = 2500;
    c->tilt_deg = 45;
    c->press_pa = 300;
    c->water_pm = 500;
    c->hotspot_dc = 150;
    c->load_cut = 1 | 2 | 4;
    c->remind_min = 0;
}

void app_decode_dip(uint16_t dip, uint8_t *chem, uint8_t *cells, bool *longlife)
{
    *chem = (uint8_t)(dip & 0x7u);
    *cells = (uint8_t)((dip >> 3) & 0x3Fu);
    *longlife = (dip >> 9) & 1u;
}

void app_reconfigure(void)
{
    app_t *a = &g_app;
    protect_init(&a->ctx, &a->cfg, &a->stats, a->dip_chem, a->dip_cells, a->dip_long, hal_millis());
}

void app_save_config(void)
{
    storage_save_config(&g_app.cfg);
}

static void save_stats_if_needed(app_t *a, uint32_t now)
{
    bool latch_changed = a->stats.latched != a->saved_latched;
    bool due = (a->ctx.stats_dirty && now - a->t_save >= SAVE_MIN_MS) || now - a->t_save >= SAVE_MAX_MS;
    if (!latch_changed && !due) return;
    /* do not stall the CPU for a flash erase in the middle of a danger
     * transition more than once: one save per latch change */
    if (storage_save_stats(&a->stats)) {
        a->saved_latched = a->stats.latched;
        a->ctx.stats_dirty = false;
    }
    a->t_save = now;
}

static void button(app_t *a, uint32_t now)
{
    bool b = hal_button();
    if (b && !a->btn_prev) { a->btn_t0 = now; a->btn_long_sent = false; }
    if (b && !a->btn_long_sent && now - a->btn_t0 >= LONG_PRESS_MS) { a->ev_long = true; a->btn_long_sent = true; }
    if (!b && a->btn_prev && !a->btn_long_sent && now - a->btn_t0 >= 30u) a->ev_short = true;  /* 30 ms debounce */
    a->btn_prev = b;
}

static void read_inputs(app_t *a, uint32_t now)
{
    bg_inputs_t *in = &a->in;
    const bg_config_t *c = &a->cfg;
    hal_adc_read(a->raw);
    in->vbat_mv = sense_voltage_mv(a->raw[ADC_VBAT], c->vdiv_x1000, c->vgain_ppm);
    in->vchg_mv = sense_voltage_mv(a->raw[ADC_VCHG], c->vdiv_x1000, c->cgain_ppm);
    in->ichg_ma = sense_current_ma(a->raw[ADC_ICHG], a->ioff_raw, c->rshunt_uohm, c->ina_gain, c->igain_ppm);
    in->t1_dc = sense_ntc_dc(a->raw[ADC_NTC1], &in->ntc1);
    in->t2_dc = sense_ntc_dc(a->raw[ADC_NTC2], &in->ntc2);
    in->water_pm = sense_water_pm(a->raw[ADC_WATER]);

    if (now - a->t_env >= 1000u) {
        a->t_env = now;
        if (!a->bme.addr) bme280_init(&a->bme);           /* hot-plug / retry */
        in->env_ok = bme280_read(&a->bme, &in->t_amb_dc, &in->rh_pm, &in->p_pa);
        in->env_has_rh = in->env_ok && a->bme.chip_id == 0x60;
        if (!in->env_ok) a->bme.addr = 0;
    }
    in->accel_ok = a->mpu.addr != 0;
    motion_take(&a->mot, &in->accel_peak_mg, &in->freefall_ms, &in->tilt_deg);
    in->shock_pulses = hal_shock_pulses();
    in->btn_short = a->ev_short;
    in->btn_long = a->ev_long;
    a->ev_short = a->ev_long = false;
}

void app_init(void)
{
    app_t *a = &g_app;
    hal_init();                       /* all outputs OFF first */

    app_defaults(&a->cfg);
    a->stats.t_min_dc = 32767;
    a->stats.t_max_dc = -32767;
    storage_load(&a->cfg, &a->stats);
    a->saved_latched = a->stats.latched;

    a->dip = hal_dip_read();
    app_decode_dip(a->dip, &a->dip_chem, &a->dip_cells, &a->dip_long);

    /* current amplifier zero: switch is off now, so no charge current */
    uint32_t sum = 0;
    for (int i = 0; i < 8; i++) { hal_adc_read(a->raw); sum += a->raw[ADC_ICHG]; hal_watchdog_kick(); }
    a->ioff_raw = (uint16_t)(sum / 8u);
    if (a->ioff_raw > 200) a->ioff_raw = 0;     /* > 160 mV: something flows -> no zero */

    bme280_init(&a->bme);
    mpu6050_init(&a->mpu);
    motion_init(&a->mot);

    uint32_t now = hal_millis();
    protect_init(&a->ctx, &a->cfg, &a->stats, a->dip_chem, a->dip_cells, a->dip_long, now);
    a->t_fast = a->t_tick = a->t_env = a->t_save = now;
    cli_banner();
}

void app_poll(void)
{
    app_t *a = &g_app;
    uint32_t now = hal_millis();

    if (now - a->t_fast >= 20u) {
        uint16_t dt = (uint16_t)(now - a->t_fast);
        a->t_fast = now;
        int32_t x, y, z;
        if (a->mpu.addr) {
            if (mpu6050_read_mg(&a->mpu, &x, &y, &z)) motion_sample(&a->mot, x, y, z, dt);
            else a->mpu.addr = 0;                  /* lost: F_SENSOR_ENV is not raised for it, */
        }                                          /* the vibration switch still works         */
        button(a, now);
    }

    if (now - a->t_tick >= BG_TICK_MS) {
        a->t_tick += BG_TICK_MS;
        if (now - a->t_tick > 1000u) a->t_tick = now;   /* fell behind (flash erase): resync */
        read_inputs(a, now);
        protect_step(&a->ctx, &a->in, &a->out, now);
        hal_out(OUT_CHG_EN,   a->out.chg_en);
        hal_out(OUT_LOAD_EN,  a->out.load_en);
        hal_out(OUT_BUZZER,   a->out.buzzer);
        hal_out(OUT_LED_RED,  a->out.led_red);
        hal_out(OUT_LED_GREEN, a->out.led_green);
        hal_out(OUT_LED_HEART, (now % 1000u) < 50u);
        if (a->ctx.clear_result) {
            cli_print(a->ctx.clear_result == 1 ? "\r\n[clear] all latches cleared\r\n"
                                               : "\r\n[clear] REFUSED: cause still present (see 'status')\r\n");
            a->ctx.clear_result = 0;
        }
        save_stats_if_needed(a, now);
    }

    int ch;
    while ((ch = hal_uart_getc()) >= 0) cli_feed((char)ch);

    hal_watchdog_kick();
    hal_idle();
}
