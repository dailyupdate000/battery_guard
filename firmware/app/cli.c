/*
 * cli.c -- serial console. Works with any terminal program (PuTTY, Tera Term,
 * Arduino serial monitor, "screen" on Linux) at 115200 baud, 8N1, through a
 * USB-UART adapter (CH340 / CP2102 / FT232, 3.3 V levels) on PA9/PA10.
 *
 * Every "set", "cal" and "defaults" is saved to flash immediately.
 */
#include "cli.h"
#include "app.h"
#include "hal.h"
#include "fmt.h"
#include "chem.h"
#include "sense.h"
#include "storage.h"
#include <stdarg.h>
#include <stddef.h>

static char s_line[64];
static uint8_t s_len;

void cli_print(const char *s)
{
    size_t n = 0;
    while (s[n]) n++;
    hal_uart_write(s, n);
}

void cli_printf(const char *f, ...)
{
    char buf[160];
    va_list ap;
    va_start(ap, f);
    int n = fmt_vsnprintf(buf, sizeof buf, f, ap);
    va_end(ap);
    hal_uart_write(buf, (size_t)(n < (int)sizeof buf ? n : (int)sizeof buf - 1));
}

/* ------------------------------------------------------------- settings */
enum { T_U8, T_U16, T_U32, T_I16 };
typedef struct {
    const char *name;
    uint8_t type, dec;
    uint16_t off;
    int32_t min, max;
    const char *help;
} cfgkey_t;

#define K(n, t, d, field, lo, hi, h) { n, t, d, (uint16_t)offsetof(bg_config_t, field), lo, hi, h }
static const cfgkey_t k_keys[] = {
    K("chem",    T_U8,  0, chem,          0, 7,        "chemistry 0 Li-ion 1 LiFePO4 2 AGM 3 flooded 4 gel 5 NiMH 6 LTO 7 custom (if DIP cells = 0)"),
    K("cells",   T_U8,  0, cells,         0, 63,       "series cells (if DIP cells = 0); lead-acid 12 V = 6"),
    K("long",    T_U8,  0, longlife,      0, 1,        "1 = long-life charge targets (if DIP cells = 0)"),
    K("cap",     T_U32, 3, capacity_mah,  100, 2000000,"capacity in Ah, e.g. 7.2"),
    K("imax",    T_U32, 3, imax_ma,       0, 100000,   "charge current limit in A, 0 = from C-rate"),
    K("vdiv",    T_U32, 3, vdiv_x1000,    1000, 60000, "voltage divider ratio, e.g. 11.0 for 100k/10k"),
    K("rshunt",  T_U32, 3, rshunt_uohm,   100, 1000000,"shunt resistance in milliohm, e.g. 5.0"),
    K("ina",     T_U16, 0, ina_gain,      1, 1000,     "current amplifier gain (INA180A1 20, A2 50, A3 100, A4 200)"),
    K("ntc2",    T_U8,  0, ntc2_mode,     0, 2,        "battery sensor 2: 0 not fitted, 1 required, 2 auto"),
    K("probe",   T_U8,  0, probe_s,       0, 255,      "wake smart chargers: close switch every N x 10 s, 0 = off"),
    K("shock",   T_U16, 3, shock_mg,      0, 15000,    "impact threshold in g above gravity, 0 = off"),
    K("tilt",    T_U16, 0, tilt_deg,      0, 180,      "tilt alarm angle in degrees (flooded lead-acid), 0 = off"),
    K("press",   T_U16, 0, press_pa,      0, 5000,     "pressure rise alarm in Pa per minute, 0 = off"),
    K("water",   T_U16, 0, water_pm,      0, 1000,     "water sensor threshold (per mille), 0 = off"),
    K("hotspot", T_U16, 1, hotspot_dc,    0, 1000,     "max difference between the 2 battery sensors, degC"),
    K("loadcut", T_U8,  0, load_cut,      0, 15,       "load off on: 1 low voltage, 2 overtemp, 4 venting, 8 water (add)"),
    K("remind",  T_U8,  0, remind_min,    0, 255,      "muted danger alarm chirps every N minutes, 0 = never"),
    K("cu.full", T_U16, 3, cu_v_full,     0, 5000,     "custom: full voltage per cell, V"),
    K("cu.max",  T_U16, 3, cu_v_max,      0, 5000,     "custom: over-voltage per cell, V"),
    K("cu.restart", T_U16, 3, cu_v_restart, 0, 5000,   "custom: restart voltage per cell, V"),
    K("cu.cutoff",  T_U16, 3, cu_v_cutoff,  0, 5000,   "custom: empty voltage per cell, V"),
    K("cu.tmin", T_I16, 1, cu_t_min,      -400, 600,   "custom: min charge temperature, degC"),
    K("cu.tmax", T_I16, 1, cu_t_max,      -400, 800,   "custom: max charge temperature, degC"),
    K("cu.crate",T_U16, 2, cu_c_max_x100, 0, 1000,     "custom: max charge current in C, e.g. 0.5"),
};
#define NKEYS (sizeof k_keys / sizeof k_keys[0])

static int32_t key_get(const cfgkey_t *k)
{
    const uint8_t *b = (const uint8_t *)&g_app.cfg + k->off;
    switch (k->type) {
    case T_U8:  return *b;
    case T_U16: return *(const uint16_t *)(const void *)b;
    case T_I16: return *(const int16_t *)(const void *)b;
    default:    return (int32_t)*(const uint32_t *)(const void *)b;
    }
}

static void key_set(const cfgkey_t *k, int32_t v)
{
    uint8_t *b = (uint8_t *)&g_app.cfg + k->off;
    switch (k->type) {
    case T_U8:  *b = (uint8_t)v; break;
    case T_U16: *(uint16_t *)(void *)b = (uint16_t)v; break;
    case T_I16: *(int16_t *)(void *)b = (int16_t)v; break;
    default:    *(uint32_t *)(void *)b = (uint32_t)v; break;
    }
}

/* "4.15" with dec = 3 -> 4150. Returns false on bad input. */
static bool parse_fixed(const char *s, int dec, int32_t *out)
{
    bool neg = false, any = false, dot = false;
    int64_t v = 0;
    int frac = 0;
    if (*s == '-') { neg = true; s++; }
    for (; *s; s++) {
        if (*s >= '0' && *s <= '9') {
            if (dot) { if (frac >= dec) continue; frac++; }
            v = v * 10 + (*s - '0');
            any = true;
            if (v > 2000000000LL) return false;
        } else if (*s == '.' && !dot) dot = true;
        else return false;
    }
    while (frac < dec) { v *= 10; frac++; if (v > 2000000000LL) return false; }
    *out = (int32_t)(neg ? -v : v);
    return any;
}

static int str_eq(const char *a, const char *b)
{
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

/* ---------------------------------------------------------------- output */
static const char *fx(char *buf, int32_t v, int dec) { return fmt_fixed(buf, v, dec); }

static const char *temp_str(char *buf, int16_t t)
{
    if (t == BG_TEMP_NONE) return "--";
    return fmt_fixed(buf, t, 1);
}

static void cmd_status(void)
{
    app_t *a = &g_app;
    bg_ctx_t *c = &a->ctx;
    const bg_inputs_t *in = &a->in;
    char b1[14], b2[14], b3[14], b4[14];

    cli_printf("state %s   battery %s x%u cells %s   %s\r\n", protect_state_name(c->st),
               c->chem->name, c->cells, c->longlife ? "long-life" : "100%",
               c->dip_ok ? (a->dip_cells ? "(DIP)" : "(console)") : "(SETTING INVALID)");
    cli_printf("battery %s V (%s V/cell)  charger side %s V  current %s A\r\n",
               fx(b1, in->vbat_mv, 3), fx(b2, c->vcell, 3), fx(b3, in->vchg_mv, 3), fx(b4, in->ichg_ma, 3));
    if (!c->chg_cmd && in->vchg_mv > 1000 && !protect_charger_ok(in))
        cli_print("NOTE: charger voltage is below the battery -- wrong charger? switch stays off\r\n");
    int32_t tgt = chem_target_mv(c->chem, c->longlife, c->t_hot);
    cli_printf("target %s V/cell  limit %s A  session %lu mAh\r\n", fx(b1, tgt, 3),
               fx(b2, protect_imax_ma(c, c->t_cold), 3), (unsigned long)(c->sess_mams / 3600000u));
    cli_printf("battery temp %s / %s C   rise %s C/min (minus air)\r\n",
               temp_str(b1, in->ntc1 == NTC_OK ? in->t1_dc : BG_TEMP_NONE),
               temp_str(b2, in->ntc2 == NTC_OK ? in->t2_dc : BG_TEMP_NONE), fx(b3, c->dtdt_dc, 1));
    if (in->env_ok)
        cli_printf("air %s C  %s %%RH  dew point %s C  %lu Pa (%ld Pa/min)\r\n", temp_str(b1, in->t_amb_dc),
                   in->env_has_rh ? fx(b2, in->rh_pm, 1) : "--",
                   in->env_has_rh ? temp_str(b3, sense_dewpoint_dc(in->t_amb_dc, in->rh_pm)) : "--",
                   (unsigned long)in->p_pa, (long)c->dp_pa);
    else cli_print("air sensor: not found\r\n");
    cli_printf("water %u/1000  motion %s tilt %d deg  load %s  charger switch %s\r\n", in->water_pm,
               in->accel_ok ? "ok" : "none", in->tilt_deg, a->out.load_en ? "ON" : "OFF",
               a->out.chg_en ? "ON" : "OFF");
    int n = 0;
    for (int k = 1; k < F_COUNT; k++) {
        if (!c->active[k]) continue;
        static const char *const sev[] = { "", "info", "HOLD", "FAULT", "DANGER" };
        cli_printf("  [%s %u] %s%s\r\n", sev[protect_severity((uint8_t)k)], k, protect_fault_name((uint8_t)k),
                   (k >= 20) ? " (latched: long press when safe)" : "");
        n++;
    }
    if (!n) cli_print("  no faults\r\n");
    if (c->muted) cli_print("  alarm muted\r\n");
}

static void cmd_stats(void)
{
    const bg_stats_t *s = &g_app.stats;
    char b1[14], b2[14];
    cli_printf("operating %lu h  sessions %lu  completed %lu  total %lu Ah\r\n",
               (unsigned long)(s->op_minutes / 60u), (unsigned long)s->sessions,
               (unsigned long)s->completed, (unsigned long)(s->mah_in / 1000u));
    cli_printf("hours >40C %lu  hours <0C %lu  hours at full %lu  empty events %lu\r\n",
               (unsigned long)(s->min_hot / 60u), (unsigned long)(s->min_cold / 60u),
               (unsigned long)(s->min_full / 60u), (unsigned long)s->deep_events);
    cli_printf("battery temp range %s .. %s C\r\n",
               s->t_min_dc == 32767 ? "--" : fmt_fixed(b1, s->t_min_dc, 1),
               s->t_max_dc == -32767 ? "--" : fmt_fixed(b2, s->t_max_dc, 1));
    cli_print("fault counts:");
    for (int k = 1; k < F_COUNT; k++) if (s->fault_count[k]) cli_printf(" %u:%u", k, s->fault_count[k]);
    cli_print("\r\n");
}

static void cmd_log(void)
{
    const bg_stats_t *s = &g_app.stats;
    cli_print("last events (oldest first): minute code value name\r\n");
    for (int i = 0; i < STATS_EVENTS; i++) {
        const bg_event_t *e = &s->ev[(s->ev_head + i) % STATS_EVENTS];
        if (!e->code) continue;
        cli_printf("  %8lu  %2u  %5u  %s\r\n", (unsigned long)e->minute, e->code, e->value, protect_fault_name(e->code));
    }
}

static void cmd_cfg(void)
{
    char b[14];
    for (unsigned i = 0; i < NKEYS; i++)
        cli_printf("  %-10s %-10s %s\r\n", k_keys[i].name, fx(b, key_get(&k_keys[i]), k_keys[i].dec), k_keys[i].help);
    cli_printf("  commissioned %u   vgain %lu  cgain %lu  igain %lu ppm   DIP 0x%03x\r\n", g_app.cfg.commissioned,
               (unsigned long)g_app.cfg.vgain_ppm, (unsigned long)g_app.cfg.cgain_ppm,
               (unsigned long)g_app.cfg.igain_ppm, g_app.dip);
}

static void cmd_raw(void)
{
    static const char *const n[ADC_COUNT] = { "vbat", "vchg", "ichg", "ntc1", "ntc2", "water" };
    for (int i = 0; i < ADC_COUNT; i++) cli_printf("  %-5s %4u\r\n", n[i], g_app.raw[i]);
    cli_printf("  ichg zero %u   ntc1 %lu ohm   ntc2 %lu ohm\r\n", g_app.ioff_raw,
               (unsigned long)sense_ntc_ohm(g_app.raw[ADC_NTC1]), (unsigned long)sense_ntc_ohm(g_app.raw[ADC_NTC2]));
}

static void cmd_set(char *key, char *val)
{
    for (unsigned i = 0; i < NKEYS; i++) {
        const cfgkey_t *k = &k_keys[i];
        if (!str_eq(key, k->name)) continue;
        int32_t v;
        if (!val || !parse_fixed(val, k->dec, &v) || v < k->min || v > k->max) {
            char b1[14], b2[14];
            cli_printf("value must be %s .. %s\r\n", fx(b1, k->min, k->dec), fx(b2, k->max, k->dec));
            return;
        }
        key_set(k, v);
        app_save_config();
        app_reconfigure();
        cli_print("ok (saved)\r\n");
        return;
    }
    cli_print("unknown setting, see 'cfg'\r\n");
}

/* cal v 12.65   cal c 12.70   cal i 2.15  (true values from a multimeter) */
static void cmd_cal(char *what, char *val)
{
    app_t *a = &g_app;
    int32_t truth;
    if (!what || !val || !parse_fixed(val, 3, &truth) || truth <= 0) {
        cli_print("usage: cal v <volt> | cal c <volt> | cal i <amp>   (value from your multimeter)\r\n");
        return;
    }
    int32_t meas;
    uint32_t *gain;
    if (str_eq(what, "v"))      { meas = a->in.vbat_mv; gain = &a->cfg.vgain_ppm; }
    else if (str_eq(what, "c")) { meas = a->in.vchg_mv; gain = &a->cfg.cgain_ppm; }
    else if (str_eq(what, "i")) { meas = a->in.ichg_ma; gain = &a->cfg.igain_ppm; }
    else { cli_print("cal v | cal c | cal i\r\n"); return; }
    if (meas <= 0) { cli_print("nothing measured: connect the battery (v), charger (c) or let current flow (i)\r\n"); return; }
    uint64_t g = (uint64_t)*gain * (uint32_t)truth / (uint32_t)meas;
    if (g < 800000u || g > 1250000u) {
        cli_print("REFUSED: more than 20 % off. Check the divider / shunt and 'set vdiv' / 'set rshunt' first.\r\n");
        return;
    }
    *gain = (uint32_t)g;
    if (str_eq(what, "v")) {
        a->cfg.commissioned = 1;
        if (a->cfg.cgain_ppm == 1000000u) a->cfg.cgain_ppm = (uint32_t)g;   /* same divider type */
    }
    app_save_config();
    app_reconfigure();
    cli_printf("ok, gain %lu ppm (saved)%s\r\n", (unsigned long)g,
               a->cfg.capacity_mah ? "" : "  -- now enter the capacity: set cap <Ah>");
}

static void cmd_help(void)
{
    cli_print(
        "status          live values, state, active faults\r\n"
        "stats / log     life-span statistics / last events\r\n"
        "cfg             all settings\r\n"
        "set <key> <v>   change a setting (saved), e.g. set cap 7.2\r\n"
        "cal v|c|i <v>   calibrate battery V / charger V / current with a multimeter\r\n"
        "mute            silence the alarm (charger stays OFF)\r\n"
        "clear           clear latched dangers if the cause is gone (= long press)\r\n"
        "raw             raw ADC values\r\n"
        "defaults        reset settings (statistics kept)\r\n"
        "erase yes       erase settings AND statistics\r\n");
}

void cli_banner(void)
{
    cli_printf("\r\nBattery Guardian %s on %s  (reset cause 0x%lx)  type 'help'\r\n", BG_FW_VERSION,
               hal_board_name(), (unsigned long)hal_reset_cause());
    if (!g_app.cfg.commissioned)
        cli_print("NOT COMMISSIONED: charging is blocked. See docs/05_user_manual.md 'First start'.\r\n");
}

void cli_exec(char *line)
{
    char *argv[4] = { 0 };
    int argc = 0;
    for (char *p = line; *p && argc < 4;) {
        while (*p == ' ') *p++ = 0;
        if (!*p) break;
        argv[argc++] = p;
        while (*p && *p != ' ') p++;
    }
    if (!argc) return;
    const char *c = argv[0];
    if (str_eq(c, "help") || str_eq(c, "?")) cmd_help();
    else if (str_eq(c, "status") || str_eq(c, "s")) cmd_status();
    else if (str_eq(c, "stats")) cmd_stats();
    else if (str_eq(c, "log")) cmd_log();
    else if (str_eq(c, "cfg")) cmd_cfg();
    else if (str_eq(c, "raw")) cmd_raw();
    else if (str_eq(c, "set")) { if (argc >= 2) cmd_set(argv[1], argv[2]); else cmd_cfg(); }
    else if (str_eq(c, "cal")) cmd_cal(argv[1], argv[2]);
    else if (str_eq(c, "mute")) { protect_mute(&g_app.ctx); cli_print("alarm muted, charger stays OFF\r\n"); }
    else if (str_eq(c, "clear")) {
        int left = protect_clear(&g_app.ctx, &g_app.in);
        g_app.ctx.clear_result = 0;
        cli_print(left ? "REFUSED: cause still present (see 'status')\r\n" : "cleared\r\n");
    }
    else if (str_eq(c, "defaults")) {
        bg_config_t old = g_app.cfg;
        app_defaults(&g_app.cfg);
        g_app.cfg.vgain_ppm = old.vgain_ppm; g_app.cfg.cgain_ppm = old.cgain_ppm; g_app.cfg.igain_ppm = old.igain_ppm;
        app_save_config(); app_reconfigure();
        cli_print("settings reset (calibration kept, commissioning required again)\r\n");
    }
    else if (str_eq(c, "erase")) {
        if (argc >= 2 && str_eq(argv[1], "yes")) {
            uint32_t keep = g_app.stats.latched;   /* a danger latch is NOT erased */
            storage_erase_all();
            app_defaults(&g_app.cfg);
            uint8_t *p = (uint8_t *)&g_app.stats;
            for (unsigned i = 0; i < sizeof g_app.stats; i++) p[i] = 0;
            g_app.stats.t_min_dc = 32767; g_app.stats.t_max_dc = -32767;
            g_app.stats.latched = keep;
            if (keep) storage_save_stats(&g_app.stats);
            app_reconfigure();
            cli_print(keep ? "flash erased (danger latch kept)\r\n" : "flash erased\r\n");
        } else cli_print("type 'erase yes' to erase settings and statistics\r\n");
    }
    else cli_print("unknown command, type 'help'\r\n");
}

void cli_feed(char ch)
{
    if (ch == '\r' || ch == '\n') {
        if (!s_len) return;
        cli_print("\r\n");
        s_line[s_len] = 0;
        s_len = 0;
        cli_exec(s_line);
        cli_print("> ");
    } else if (ch == 8 || ch == 127) {
        if (s_len) { s_len--; cli_print("\b \b"); }
    } else if (ch >= ' ' && s_len < sizeof s_line - 1) {
        s_line[s_len++] = ch;
        hal_uart_write(&ch, 1);           /* echo */
    }
}
