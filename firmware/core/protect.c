/*
 * protect.c -- Battery Guardian protection engine.
 *
 * Read docs/03_firmware_guide.md section "Protection engine" first; this
 * file follows it step by step. In short, every 100 ms:
 *
 *   1. derive values      (voltage per cell, hottest / coldest sensor, rates)
 *   2. raw conditions     (one bool per fault code, with hysteresis)
 *   3. debounce + latch   (DANGER codes latch and survive power loss)
 *   4. charge state machine (IDLE / CHARGING / DONE / FLOAT / STOPPED)
 *   5. load switch        (deep-discharge protection)
 *   6. statistics         (life-span log)
 *   7. alarm + LEDs
 *
 * Safety rules that the code below must never break:
 *   R1  The charger switch is on ONLY in CHARGING, in FLOAT-on, or during
 *       a requested probe -- and never while any HOLD/FAULT/DANGER is active.
 *   R2  A DANGER latch is cleared only by protect_clear() (button long press
 *       or console) and only if its cause is gone. Muting never clears it.
 *   R3  Unknown is unsafe: a missing temperature or an unset configuration
 *       stops charging.
 */
#include "protect.h"
#include "chem.h"
#include "sense.h"

#define TICKS(ms)      ((uint16_t)((ms) / BG_TICK_MS))
#define MIN_MS         60000u
#define HOUR_MS        3600000u
#define I_IDLE_MA      30        /* below: "no current"                        */

/* ------------------------------------------------------------ fault table */
typedef struct { uint8_t sev; uint16_t deb; uint32_t hold_ms; const char *name; } fdesc_t;

static const fdesc_t k_f[F_COUNT] = {
    [F_NONE]         = { SEV_NONE,   0,   0,       "none" },
    [F_CONFIG]       = { SEV_FAULT,  TICKS(2000), 0, "setting does not fit battery" },
    [F_UNCAL]        = { SEV_HOLD,   1,   0,       "not commissioned (cal v / set cap)" },
    [F_NTC1]         = { SEV_FAULT,  TICKS(500), 0, "battery sensor 1 broken" },
    [F_NTC2]         = { SEV_FAULT,  TICKS(500), 0, "battery sensor 2 broken" },
    [F_CHG_OV]       = { SEV_FAULT,  TICKS(1000), 0, "charger voltage too high" },
    [F_COLD]         = { SEV_HOLD,   TICKS(2000), 0, "battery too cold to charge" },
    [F_WARM]         = { SEV_HOLD,   TICKS(2000), 0, "battery too warm to charge" },
    [F_AMBIENT]      = { SEV_HOLD,   TICKS(5000), 0, "enclosure air too hot/cold" },
    [F_COLD_CURRENT] = { SEV_FAULT,  TICKS(3000), 10 * MIN_MS, "charger too strong for cold battery" },
    [F_OVERCURRENT]  = { SEV_FAULT,  TICKS(2000), MIN_MS, "charge current too high" },
    [F_FROZEN]       = { SEV_HOLD,   TICKS(2000), 0, "lead-acid may be frozen" },
    [F_CONDENSATION] = { SEV_INFO,   TICKS(10000), 0, "condensation risk" },
    [F_HW_CUTOFF]    = { SEV_INFO,   TICKS(10000), 0, "hardware cut-off open" },
    [F_LOW_BATT]     = { SEV_INFO,   1,   0,       "battery empty, load off" },
    [F_SHOCK_SW]     = { SEV_FAULT,  1,   10 * MIN_MS, "shock / vibration" },
    [F_PRESSURE]     = { SEV_FAULT,  1,   10 * MIN_MS, "pressure rising in box" },
    [F_PRECHARGE]    = { SEV_FAULT,  TICKS(3000), 10 * MIN_MS, "too much current into empty cell" },
    [F_HOTSPOT]      = { SEV_FAULT,  TICKS(5000), 0, "battery sensors differ (hot spot)" },
    [F_SENSOR_ENV]   = { SEV_INFO,   TICKS(5000), 0, "air/motion sensor missing" },
    [D_OVERVOLT]     = { SEV_DANGER, TICKS(1000), 0, "OVER-VOLTAGE" },
    [D_OVERTEMP]     = { SEV_DANGER, TICKS(1000), 0, "OVER-TEMPERATURE" },
    [D_DTDT]         = { SEV_DANGER, TICKS(30000), 0, "BATTERY HEATING FAST" },
    [D_SHOCK]        = { SEV_DANGER, 1,   0,       "IMPACT / DROP" },
    [D_TILT]         = { SEV_DANGER, TICKS(5000), 0, "TIPPED OVER" },
    [D_WATER]        = { SEV_DANGER, TICKS(2000), 0, "WATER IN BOX" },
    [D_OVERCHARGE]   = { SEV_DANGER, 1,   0,       "TOO MUCH CHARGE (Ah)" },
    [D_TIMER]        = { SEV_DANGER, 1,   0,       "CHARGE TIME > 24 h" },
    [D_SWITCH_STUCK] = { SEV_DANGER, TICKS(3000), 0, "SWITCH STUCK ON - UNPLUG CHARGER" },
    [D_REPEAT_OC]    = { SEV_DANGER, 1,   0,       "REPEATED OVER-CURRENT" },
    [D_VENT]         = { SEV_DANGER, 1,   0,       "CELL VENTING SUSPECTED" },
    [D_DEEP]         = { SEV_DANGER, TICKS(5000), 0, "DEEP DISCHARGED - INSPECT" },
};

bg_sev_t protect_severity(uint8_t code) { return code < F_COUNT ? (bg_sev_t)k_f[code].sev : SEV_NONE; }
const char *protect_fault_name(uint8_t code) { return code < F_COUNT ? k_f[code].name : "?"; }

const char *protect_state_name(bg_state_t st)
{
    static const char *const n[] = { "IDLE", "CHARGING", "DONE", "FLOAT", "STOPPED" };
    return (unsigned)st < 5u ? n[st] : "?";
}

#define LATCH_BIT(code) (1u << ((code) - 20))

/* --------------------------------------------------------------- helpers */
static bool is_lithium(const bg_ctx_t *c) { return (c->chem->flags & CHF_LITHIUM) != 0; }
static bool is_lead(const bg_ctx_t *c)    { return (c->chem->flags & CHF_LEAD) != 0; }
static bool is_nimh(const bg_ctx_t *c)    { return (c->chem->flags & CHF_NIMH) != 0; }

static uint32_t cap_mah(const bg_ctx_t *c) { return c->cfg->capacity_mah; }

/* capacity * C-rate (x100) -> mA */
static int32_t c_rate_ma(const bg_ctx_t *c, uint32_t c_x100)
{
    return (int32_t)((uint64_t)cap_mah(c) * c_x100 / 100u);
}

int32_t protect_imax_ma(const bg_ctx_t *c, int16_t t_cold_dc)
{
    int32_t lim = c->cfg->imax_ma ? (int32_t)c->cfg->imax_ma : c_rate_ma(c, c->chem->c_max_x100);
    if (t_cold_dc != BG_TEMP_NONE && t_cold_dc < c->chem->t_cold) {
        int32_t cold = c_rate_ma(c, c->chem->c_cold_x100);
        if (cold && cold < lim) lim = cold;
    }
    return lim;
}

static void log_event(bg_ctx_t *c, uint8_t code, int32_t value)
{
    bg_stats_t *s = c->stats;
    if (!s) return;
    if (s->fault_count[code] < 255) s->fault_count[code]++;
    bg_event_t *e = &s->ev[s->ev_head % STATS_EVENTS];
    e->code = code;
    e->value = (uint16_t)(value < 0 ? 0 : (value > 65535 ? 65535 : value));
    e->minute = s->op_minutes;
    s->ev_head = (uint8_t)((s->ev_head + 1) % STATS_EVENTS);
    c->stats_dirty = true;
}

static void set_state(bg_ctx_t *c, bg_state_t st)
{
    if (c->st != st) { c->st = st; c->t_state = c->now; }
}

static void session_end(bg_ctx_t *c, bool completed)
{
    if (!c->sess_start) return;
    if (c->stats) {
        c->stats->mah_in += (uint32_t)(c->sess_mams / 3600000u);
        if (completed) c->stats->completed++;
        c->stats_dirty = true;
    }
    c->sess_start = 0;
    c->sess_mams = 0;
    c->t_session_end = c->now;
}

static void session_start(bg_ctx_t *c)
{
    if (c->sess_start) return;               /* resume the open session */
    c->sess_start = c->now ? c->now : 1;
    c->sess_mams = 0;
    c->sess_vpeak = 0;
    c->done_deb = c->ndv_deb = 0;
    if (c->stats) { c->stats->sessions++; c->stats_dirty = true; }
}

/* ------------------------------------------------------------------ init */
void protect_init(bg_ctx_t *c, const bg_config_t *cfg, bg_stats_t *stats,
                  uint8_t dip_chem, uint8_t dip_cells, bool dip_long, uint32_t now_ms)
{
    uint8_t *p = (uint8_t *)c;
    for (unsigned i = 0; i < sizeof *c; i++) p[i] = 0;
    c->cfg = cfg;
    c->stats = stats;
    c->now = now_ms;
    if (dip_cells) { c->chem_id = dip_chem; c->cells = dip_cells; c->longlife = dip_long; }
    else           { c->chem_id = cfg->chem; c->cells = cfg->cells; c->longlife = cfg->longlife != 0; }
    c->dip_ok = c->chem_id < CHEM_COUNT && c->cells > 0 && c->cells <= 63;
    c->chem = chem_get(c->chem_id, cfg, &c->chem_scratch);
    c->st = ST_IDLE;
    c->t_state = now_ms;
    c->t_chg_cmd = now_ms;          /* switch is off from this moment */
    c->load_on = true;
    c->t_probe = now_ms;
    c->t_min_tick = now_ms;
    c->t_hot = c->t_cold = BG_TEMP_NONE;
    if (stats) c->latched = stats->latched;  /* a latch survives power loss */
    for (int code = 20; code < F_COUNT; code++)
        if (c->latched & LATCH_BIT(code)) c->active[code] = 1;
}

/* ------------------------------------------------------- 1. derived values */
static void derive(bg_ctx_t *c, const bg_inputs_t *in)
{
    c->vcell = c->cells ? in->vbat_mv / c->cells : 0;

    bool t1 = in->ntc1 == NTC_OK;
    bool t2 = in->ntc2 == NTC_OK && c->cfg->ntc2_mode != 0;
    if (t2) c->ntc2_seen = true;
    c->t_hot = c->t_cold = BG_TEMP_NONE;
    if (t1) c->t_hot = c->t_cold = in->t1_dc;
    if (t2) {
        if (c->t_hot == BG_TEMP_NONE || in->t2_dc > c->t_hot)  c->t_hot = in->t2_dc;
        if (c->t_cold == BG_TEMP_NONE || in->t2_dc < c->t_cold) c->t_cold = in->t2_dc;
    }

    /* every 10 s: history for rate of temperature rise and pressure rise */
    if (c->now - c->t_hist_last >= 10000u || c->t_hist_n == 0) {
        c->t_hist_last = c->now;
        int16_t amb = in->env_ok ? in->t_amb_dc : BG_TEMP_NONE;
        c->t_hist[c->t_hist_i] = c->t_hot;
        c->a_hist[c->t_hist_i] = amb;
        c->p_hist[c->t_hist_i] = in->env_ok ? in->p_pa : 0;
        /* compare with the slot written 60 s ago */
        if (c->t_hist_n >= HIST_SLOTS - 1) {
            uint8_t j = (uint8_t)((c->t_hist_i + 1) % HIST_SLOTS);
            int16_t t0 = c->t_hist[j], a0 = c->a_hist[j];
            if (t0 != BG_TEMP_NONE && c->t_hot != BG_TEMP_NONE) {
                int32_t d = c->t_hot - t0;
                if (a0 != BG_TEMP_NONE && amb != BG_TEMP_NONE) d -= (amb - a0);   /* sun, weather */
                c->dtdt_dc = (int16_t)d;
            } else c->dtdt_dc = 0;
            uint32_t p0 = c->p_hist[j];
            c->dp_pa = (p0 && in->env_ok) ? (int32_t)in->p_pa - (int32_t)p0 : 0;
        }
        c->t_hist_i = (uint8_t)((c->t_hist_i + 1) % HIST_SLOTS);
        if (c->t_hist_n < HIST_SLOTS) c->t_hist_n++;
    }
}

/* ----------------------------------------------------- 2. raw conditions */
static bool charger_present(const bg_ctx_t *c, const bg_inputs_t *in)
{
    /* Valid only while the switch is OFF (with the switch on, the charger
     * side is connected to the battery). Half the battery voltage is enough:
     * a charger that is lower than the battery simply delivers no current. */
    int32_t half = in->vbat_mv / 2;
    return in->vchg_mv > 1000 && in->vchg_mv > half;
}

/* The switch may be CLOSED only on a charger that is at least as high as the
 * battery (5 % allowed for an uncalibrated charger divider). A lower charger
 * -- for example a 12 V charger on a 24 V battery -- delivers nothing, and a
 * charger without an output diode would be fed BACKWARDS by the battery. The
 * INA180 measures one direction only, so that reverse current is invisible:
 * it must be prevented, not detected. Valid only with the switch open. */
bool protect_charger_ok(const bg_inputs_t *in)
{
    return in->vchg_mv > 1000 && (int64_t)in->vchg_mv * 100 >= (int64_t)in->vbat_mv * 95;
}

static void conditions(bg_ctx_t *c, const bg_inputs_t *in, bool cond[F_COUNT])
{
    const bg_chem_t *ch = c->chem;
    const bg_config_t *cfg = c->cfg;
    const uint8_t *a = c->active;
    int32_t v = c->vcell;
    bool sw_on = c->chg_cmd;
    bool sw_off_settled = !c->chg_cmd && (c->now - c->t_chg_cmd) >= 1000u;
    int32_t i = in->ichg_ma;
    int16_t th = c->t_hot, tc = c->t_cold;

    for (int k = 0; k < F_COUNT; k++) cond[k] = false;

    /* configuration */
    cond[F_CONFIG] = !c->dip_ok || v < ch->v_plaus_min;
    cond[F_UNCAL]  = !cfg->commissioned || cfg->capacity_mah == 0;

    /* temperature sensors (R3: unknown is unsafe) */
    cond[F_NTC1] = in->ntc1 != NTC_OK;
    if (cfg->ntc2_mode == 1)      cond[F_NTC2] = in->ntc2 != NTC_OK;
    else if (cfg->ntc2_mode == 2) cond[F_NTC2] = c->ntc2_seen && in->ntc2 != NTC_OK;

    /* charger voltage, judged with the switch open (15 % above maximum) */
    if (sw_off_settled && charger_present(c, in)) {
        int32_t lim = (int32_t)c->cells * ch->v_max;
        cond[F_CHG_OV] = in->vchg_mv > lim + lim * (a[F_CHG_OV] ? 10 : 15) / 100;
    } else cond[F_CHG_OV] = a[F_CHG_OV] && !sw_on && charger_present(c, in);

    if (th != BG_TEMP_NONE) {
        cond[F_WARM]     = th > ch->t_chg_max - (a[F_WARM] ? 30 : 0);
        cond[D_OVERTEMP] = th >= ch->t_crit;
    }
    if (tc != BG_TEMP_NONE) {
        cond[F_COLD] = tc < ch->t_chg_min + (a[F_COLD] ? 20 : 0);
        if (is_lead(c))   /* frozen electrolyte: cold AND discharged; stays until above 0 degC */
            cond[F_FROZEN] = a[F_FROZEN] ? tc < 0 : (tc < -100 && !sw_on && v < 2000);
    }
    if (in->env_ok)
        cond[F_AMBIENT] = a[F_AMBIENT] ? (in->t_amb_dc > 470 || in->t_amb_dc < -270)
                                       : (in->t_amb_dc > 500 || in->t_amb_dc < -300);
    cond[F_SENSOR_ENV] = !in->env_ok;

    if (in->env_ok && in->env_has_rh && tc != BG_TEMP_NONE)
        cond[F_CONDENSATION] = tc < sense_dewpoint_dc(in->t_amb_dc, in->rh_pm) + 20;

    if (in->ntc1 == NTC_OK && in->ntc2 == NTC_OK && cfg->ntc2_mode && cfg->hotspot_dc) {
        int32_t d = in->t1_dc - in->t2_dc;
        if (d < 0) d = -d;
        cond[F_HOTSPOT] = d > (int32_t)cfg->hotspot_dc - (a[F_HOTSPOT] ? 30 : 0);
    }

    /* rate of rise: battery minus air, over 60 s */
    if (c->t_hist_n >= 7 && ch->dtdt_alarm)
        cond[D_DTDT] = c->dtdt_dc >= (int16_t)ch->dtdt_alarm;

    /* voltage */
    cond[D_OVERVOLT] = c->dip_ok && v >= ch->v_max;
    if (is_lithium(c) && ch->v_deep && !c->deep_override)
        cond[D_DEEP] = v >= ch->v_plaus_min && v < ch->v_deep;

    /* current */
    if (sw_on && cap_mah(c)) {
        int32_t lim = protect_imax_ma(c, BG_TEMP_NONE);
        int32_t cold_lim = c_rate_ma(c, ch->c_cold_x100);
        bool cold = tc != BG_TEMP_NONE && tc < ch->t_cold;
        if (cold && cold_lim && i > cold_lim + cold_lim / 10) cond[F_COLD_CURRENT] = true;
        else if (lim && i > lim + lim / 10)                     cond[F_OVERCURRENT] = true;
        if (is_lithium(c) && v < ch->v_precharge) {
            int32_t pre = c_rate_ma(c, ch->c_pre_x100);
            cond[F_PRECHARGE] = pre && i > pre + pre / 10;
        }
        if (c->sess_start && ch->ah_limit_pct) {
            uint64_t lim_mams = (uint64_t)cap_mah(c) * ch->ah_limit_pct / 100u * 3600000u;
            cond[D_OVERCHARGE] = c->sess_mams > lim_mams;
        }
    }
    if (c->sess_start) cond[D_TIMER] = (c->now - c->sess_start) > 24u * HOUR_MS;

    /* switch health */
    {
        int32_t thr = c_rate_ma(c, 2);          /* C/50 */
        if (thr < 100) thr = 100;
        cond[D_SWITCH_STUCK] = sw_off_settled && i > thr;
        cond[F_HW_CUTOFF] = sw_on && (c->now - c->t_chg_cmd) > 5000u && i < I_IDLE_MA &&
                            in->vchg_mv - in->vbat_mv > 500;
    }

    /* environment: shock, tilt, water, pressure */
    if (cfg->shock_mg) {
        bool hit = in->accel_ok && (in->accel_peak_mg >= (int32_t)cfg->shock_mg || in->freefall_ms >= 150);
        if (is_lithium(c)) cond[D_SHOCK] = hit;
        else if (hit)      cond[F_SHOCK_SW] = true;
        if (in->shock_pulses >= 3) cond[F_SHOCK_SW] = true;
    }
    if ((ch->flags & CHF_SPILL) && in->accel_ok && cfg->tilt_deg)
        cond[D_TILT] = in->tilt_deg >= (int16_t)cfg->tilt_deg;
    if (cfg->water_pm)
        cond[D_WATER] = in->water_pm < cfg->water_pm;
    if (cfg->press_pa && in->env_ok && c->t_hist_n >= 7 && c->dp_pa >= (int32_t)cfg->press_pa) {
        if (c->dtdt_dc >= 3) cond[D_VENT] = true;    /* + 0.3 degC/min: venting? */
        else                 cond[F_PRESSURE] = true;
    }
}

/* -------------------------------------------- 3. debounce, latch, timing */
static void latch(bg_ctx_t *c, uint8_t code, int32_t value)
{
    if (code < 20) return;
    if (!(c->latched & LATCH_BIT(code))) {
        c->latched |= LATCH_BIT(code);
        if (c->stats) c->stats->latched = c->latched;
        log_event(c, code, value);
        session_end(c, false);
    }
}

static void debounce(bg_ctx_t *c, const bool cond[F_COUNT], int32_t value)
{
    for (int k = 1; k < F_COUNT; k++) {
        const fdesc_t *d = &k_f[k];
        if (k == F_LOW_BATT) continue;                          /* owned by load_step() */
        if (cond[k]) {
            if (c->deb[k] < 0xFFFF) c->deb[k]++;
            if (c->deb[k] >= d->deb && !c->active[k]) {
                c->active[k] = 1;
                if (d->sev == SEV_DANGER) latch(c, (uint8_t)k, value);
                else if (d->sev == SEV_FAULT) log_event(c, (uint8_t)k, value);
                if (k == F_OVERCURRENT) {
                    c->oc_times[c->oc_idx % 3] = c->now ? c->now : 1;
                    c->oc_idx++;
                    if (c->oc_idx >= 3) {
                        uint32_t oldest = c->oc_times[c->oc_idx % 3];
                        if (oldest && c->now - oldest <= HOUR_MS) {
                            c->active[D_REPEAT_OC] = 1;
                            latch(c, D_REPEAT_OC, value);
                        }
                    }
                }
            }
            if (c->active[k] && d->hold_ms) c->hold_until[k] = c->now + d->hold_ms;
        } else {
            c->deb[k] = 0;
            if (d->sev == SEV_DANGER) continue;                 /* latched: R2 */
            if (d->hold_ms && c->active[k] && (int32_t)(c->hold_until[k] - c->now) > 0) continue;
            c->active[k] = 0;
        }
    }
    /* latched codes stay active */
    for (int k = 20; k < F_COUNT; k++)
        if (c->latched & LATCH_BIT(k)) c->active[k] = 1;
}

static void evaluate_worst(bg_ctx_t *c)
{
    bg_sev_t worst = SEV_NONE;
    uint8_t code = 0;
    uint32_t mask = 0;
    for (int k = 1; k < F_COUNT; k++) {
        if (!c->active[k]) continue;
        bg_sev_t s = (bg_sev_t)k_f[k].sev;
        if (s >= SEV_FAULT) mask |= 1u << k;
        if (s > worst || (s == worst && code == 0)) { worst = s; code = (uint8_t)k; }
    }
    /* a NEW fault or danger after muting sounds the alarm again */
    if (c->muted && (mask & ~c->mute_mask)) c->muted = false;
    if (worst < SEV_FAULT) c->muted = false;       /* next alarm sounds again */
    if (!c->muted) c->mute_mask = 0;
    c->worst = worst;
    c->worst_code = code;
}

/* ------------------------------------------------- 4. charge state machine */
static bool blocked(const bg_ctx_t *c)
{
    for (int k = 1; k < F_COUNT; k++)
        if (c->active[k] && k_f[k].sev >= SEV_HOLD) return true;
    return c->latched != 0;
}

static bool charge_step(bg_ctx_t *c, const bg_inputs_t *in)
{
    const bg_chem_t *ch = c->chem;
    int32_t v = c->vcell, i = in->ichg_ma;
    int32_t target = chem_target_mv(ch, c->longlife, c->t_hot);
    int32_t term = c_rate_ma(c, ch->c_term_x1000) / 10;      /* C x1000 -> mA */
    bool present_off = !c->chg_cmd && charger_present(c, in);
    bool can_close = !c->chg_cmd && protect_charger_ok(in);   /* see protect_charger_ok */

    if (blocked(c)) {
        if (c->st != ST_STOPPED) set_state(c, ST_STOPPED);
        c->probe_phase = 0;
        return false;
    }

    switch (c->st) {
    case ST_STOPPED:
        set_state(c, ST_IDLE);
        return false;

    case ST_IDLE:
        /* Close the switch only after the charger has been looked at with the
         * switch open for 2.5 s: F_CHG_OV and the "switch off" checks
         * (F_FROZEN, F_SWITCH_STUCK) need that time to debounce. */
        if (present_off && can_close && c->now - c->t_chg_cmd >= 2500u) {
            session_start(c);
            set_state(c, ST_CHARGING);
            c->t_low_i = 0;
            return true;
        }
        /* charger absent for a while ends an interrupted session */
        if (c->sess_start && c->now - c->t_state > 10000u) session_end(c, false);
        /* probe: some "smart" chargers start only when they see a battery */
        if (c->cfg->probe_s && !c->chg_cmd && c->now - c->t_probe >= (uint32_t)c->cfg->probe_s * 10000u) {
            c->t_probe = c->now;
            c->probe_phase = 2;
        }
        if (c->probe_phase == 2) {
            if (c->now - c->t_probe < 5000u) {
                if (i > I_IDLE_MA && c->now - c->t_probe > 1000u) {
                    c->probe_phase = 0;
                    session_start(c);
                    set_state(c, ST_CHARGING);
                }
                return true;
            }
            c->probe_phase = 0;
        }
        return false;

    case ST_CHARGING: {
        /* end of charge */
        bool done = false;
        if (v >= target) { if (++c->done_deb >= TICKS(3000)) done = true; }
        else if (!is_nimh(c) && term && i <= term && i > I_IDLE_MA && v >= target - ch->taper_mv) {
            if (++c->done_deb >= TICKS(10000)) done = true;     /* current tapered off */
        } else c->done_deb = 0;

        if (is_nimh(c) && c->now - c->sess_start > 10u * MIN_MS) {
            if (v > c->sess_vpeak) c->sess_vpeak = v;
            if (ch->ndv_mv && c->sess_vpeak - v >= (int32_t)ch->ndv_mv) {
                if (++c->ndv_deb >= TICKS(5000)) done = true;   /* -dV */
            } else c->ndv_deb = 0;
            if (ch->dtdt_done && c->t_hist_n >= 7 && c->dtdt_dc >= (int16_t)ch->dtdt_done) done = true;
        }
        if (done) {
            session_end(c, true);
            set_state(c, (is_lead(c) && ch->v_float) ? ST_FLOAT : ST_DONE);
            c->float_on = false;
            c->restart_deb = 0;
            return false;
        }

        /* Hardware cut-off (thermostat / comparator) open: it decides, wait. */
        if (c->active[F_HW_CUTOFF]) { c->t_low_i = 0; return true; }

        /* No current: open the switch for 1 s and look at the charger. */
        if (c->probe_phase == 1) {
            if (c->now - c->t_low_i < 1000u) return false;
            c->probe_phase = 0;
            if (!charger_present(c, in)) { set_state(c, ST_IDLE); return false; }
            /* charger there but delivering nothing: it has finished by itself */
            session_end(c, v >= target - ch->taper_mv - 50);
            set_state(c, (is_lead(c) && ch->v_float) ? ST_FLOAT : ST_DONE);
            return false;
        }
        if (i < I_IDLE_MA) {
            if (!c->t_low_i) c->t_low_i = c->now;
            if (c->now - c->t_low_i >= 30000u) { c->probe_phase = 1; c->t_low_i = c->now; return false; }
        } else c->t_low_i = 0;
        return true;
    }

    case ST_DONE: {
        if (!c->chg_cmd && c->now - c->t_state > 2000u && !charger_present(c, in)) {
            set_state(c, ST_IDLE); return false;
        }
        int32_t rs = chem_restart_mv(ch, c->longlife);
        if (rs && v < rs && can_close && c->now - c->t_state >= 30u * MIN_MS) {
            if (++c->restart_deb >= TICKS(60000)) {
                session_start(c);
                set_state(c, ST_CHARGING);
                return true;
            }
        } else c->restart_deb = 0;
        return false;
    }

    case ST_FLOAT: {
        if (!c->float_on && c->now - c->t_state > 2000u && !charger_present(c, in)) {
            set_state(c, ST_IDLE); return false;
        }
        int32_t fl = chem_float_mv(ch, c->t_hot);
        int32_t fr = (int32_t)ch->v_float_restart + (fl - (int32_t)ch->v_float);
        if (c->float_on) {
            if (v >= fl) c->float_on = false;
            /* no current for 30 s: open the switch so that the charger can be seen */
            if (in->ichg_ma < I_IDLE_MA) {
                if (!c->t_low_i) c->t_low_i = c->now;
                if (c->now - c->t_low_i >= 30000u) { c->float_on = false; c->t_state = c->now; }
            } else c->t_low_i = 0;
        } else {
            c->t_low_i = 0;
            if (v < fr && can_close) c->float_on = true;
        }
        /* heavy load: voltage below bulk restart even with charger -> full charge */
        if (v < (int32_t)ch->v_restart && (c->float_on || can_close)) {
            if (++c->restart_deb >= TICKS(60000)) {
                session_start(c);
                set_state(c, ST_CHARGING);
                return true;
            }
        } else c->restart_deb = 0;
        return c->float_on;
    }
    }
    return false;
}

/* --------------------------------------------------------- 5. load switch */
static void load_step(bg_ctx_t *c, const bg_inputs_t *in)
{
    const bg_chem_t *ch = c->chem;
    uint8_t m = c->cfg->load_cut;
    bool off = false;

    if ((m & 1) && c->dip_ok) {
        if (!c->active[F_LOW_BATT]) {
            if (c->vcell < ch->v_cutoff && c->vcell >= ch->v_plaus_min) {
                if (++c->lowv_deb >= TICKS(10000)) {
                    c->active[F_LOW_BATT] = 1;
                    c->recon_deb = 0;
                    if (c->stats) { c->stats->deep_events++; c->stats_dirty = true; }
                }
            } else c->lowv_deb = 0;
        } else {
            bool back = c->vcell > ch->v_reconnect || (c->st == ST_CHARGING && in->ichg_ma > I_IDLE_MA);
            if (back) { if (++c->recon_deb >= TICKS(30000)) { c->active[F_LOW_BATT] = 0; c->lowv_deb = 0; } }
            else c->recon_deb = 0;
        }
        off |= c->active[F_LOW_BATT] != 0;
    } else c->active[F_LOW_BATT] = 0;
    if ((m & 2) && c->t_hot != BG_TEMP_NONE && c->t_hot >= ch->t_dis_max) off = true;
    if ((m & 2) && (c->latched & LATCH_BIT(D_OVERTEMP))) off = true;
    if ((m & 4) && (c->latched & LATCH_BIT(D_VENT))) off = true;
    if ((m & 8) && (c->latched & LATCH_BIT(D_WATER))) off = true;
    c->load_on = !off;
}

/* ----------------------------------------------------------- 6. statistics */
static void stats_step(bg_ctx_t *c)
{
    bg_stats_t *s = c->stats;
    if (!s) return;
    if (c->t_hot != BG_TEMP_NONE && c->t_hot > s->t_max_dc) s->t_max_dc = c->t_hot;
    if (c->t_cold != BG_TEMP_NONE && c->t_cold < s->t_min_dc) s->t_min_dc = c->t_cold;
    if (c->now - c->t_min_tick >= MIN_MS) {
        c->t_min_tick += MIN_MS;
        s->op_minutes++;
        if (c->t_hot != BG_TEMP_NONE && c->t_hot > 400) s->min_hot++;
        if (c->t_cold != BG_TEMP_NONE && c->t_cold < 0) s->min_cold++;
        if (c->dip_ok && c->vcell >= (int32_t)c->chem->v_full - (int32_t)c->chem->taper_mv) s->min_full++;
    }
}

/* --------------------------------------------------------- 7. alarm + LEDs */
static bool blink_code(uint32_t t, uint8_t code)
{
    /* tens: long 600 ms flashes, units: short 150 ms, then 2 s pause */
    uint8_t tens = code / 10, units = code % 10;
    uint32_t len = tens * 1000u + units * 500u + 2000u;
    uint32_t p = t % len;
    if (p < tens * 1000u) return (p % 1000u) < 600u;
    p -= tens * 1000u;
    if (p < units * 500u) return (p % 500u) < 150u;
    return false;
}

static void outputs(bg_ctx_t *c, bg_outputs_t *out)
{
    uint32_t t = c->now;
    out->chg_en = c->chg_cmd;
    out->load_en = c->load_on;

    out->buzzer = false;
    if (c->worst >= SEV_FAULT) {
        if (!c->muted) {
            out->buzzer = (c->worst == SEV_DANGER) ? (t % 1000u) < 500u : (t % 2000u) < 100u;
        } else if (c->worst == SEV_DANGER && c->cfg->remind_min) {
            uint32_t iv = (uint32_t)c->cfg->remind_min * MIN_MS;
            if (t - c->t_last_remind >= iv) c->t_last_remind = t;
            out->buzzer = (t - c->t_last_remind) < 150u;
        }
    }
    out->led_red = c->worst >= SEV_HOLD ? blink_code(t, c->worst_code) : false;
    switch (c->st) {
    case ST_CHARGING: out->led_green = true; break;
    case ST_DONE: case ST_FLOAT: out->led_green = (t % 2000u) < 1000u; break;
    case ST_IDLE: out->led_green = (t % 3000u) < 50u; break;
    default: out->led_green = false; break;
    }
}

/* ------------------------------------------------------------------- step */
void protect_step(bg_ctx_t *c, const bg_inputs_t *in, bg_outputs_t *out, uint32_t now_ms)
{
    uint32_t dt = now_ms - c->now;
    c->now = now_ms;

    /* coulomb counting (only current that really flows through the switch) */
    if (c->chg_cmd && c->sess_start && in->ichg_ma > 0 && dt < 1000u)
        c->sess_mams += (uint64_t)in->ichg_ma * dt;

    derive(c, in);
    bool cond[F_COUNT];
    conditions(c, in, cond);
    int32_t value = c->vcell;
    debounce(c, cond, value);
    evaluate_worst(c);

    if (in->btn_short) protect_mute(c);
    if (in->btn_long)  protect_clear(c, in);

    bool on = charge_step(c, in);
    if (blocked(c)) on = false;                   /* R1, belt and braces */
    if (on != c->chg_cmd) { c->chg_cmd = on; c->t_chg_cmd = now_ms; }

    load_step(c, in);
    stats_step(c);
    evaluate_worst(c);
    outputs(c, out);
}

void protect_mute(bg_ctx_t *c)
{
    c->muted = true;
    c->t_last_remind = c->now;
    uint32_t mask = 0;
    for (int k = 1; k < F_COUNT; k++)
        if (c->active[k] && k_f[k].sev >= SEV_FAULT) mask |= 1u << k;
    c->mute_mask = mask;
}

int protect_clear(bg_ctx_t *c, const bg_inputs_t *in)
{
    if (!c->latched) { c->clear_result = 1; return 0; }
    bool cond[F_COUNT];
    conditions(c, in, cond);
    /* generic: never clear while the battery is above its charge limit */
    bool hot = c->t_hot != BG_TEMP_NONE && c->t_hot > c->chem->t_chg_max;
    int left = 0;
    for (int k = 20; k < F_COUNT; k++) {
        if (!(c->latched & LATCH_BIT(k))) continue;
        bool still = cond[k] || hot;
        if (k == D_DEEP && !hot) {
            /* the user inspected the battery and accepts it: charge it, but
             * only at pre-charge current (F_PRECHARGE watches that) */
            still = false;
            c->deep_override = true;
        }
        if (still) { left++; continue; }
        c->latched &= ~LATCH_BIT(k);
        c->active[k] = 0;
        c->deb[k] = 0;
    }
    if (c->stats) { c->stats->latched = c->latched; c->stats_dirty = true; }
    c->clear_result = left ? 2 : 1;
    if (!left) c->muted = false;
    return left;
}
