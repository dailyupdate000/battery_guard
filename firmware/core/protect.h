/*
 * protect.h -- the protection engine: decides every 100 ms whether the
 * charger switch may be on, drives alarm and LEDs, counts statistics.
 *
 * It is pure logic: inputs (bg_inputs_t) in, outputs (bg_outputs_t) out. No
 * hardware access, so tests/host runs it with simulated batteries.
 */
#ifndef PROTECT_H
#define PROTECT_H
#include "bg_types.h"

#define HIST_SLOTS   7      /* one sample every 10 s: now + 60 s back       */

typedef struct {
    /* settings resolved at start-up */
    const bg_config_t *cfg;
    const bg_chem_t   *chem;
    bg_chem_t          chem_scratch;
    uint8_t  chem_id, cells;
    bool     longlife;
    bool     dip_ok;           /* DIP switch gave a valid setting            */
    bg_stats_t *stats;         /* persistent statistics (may be NULL)       */

    /* state */
    bg_state_t st;
    uint32_t now;
    uint32_t t_state;          /* time the state was entered                */
    bool     chg_cmd;          /* switch command last tick                  */
    bool     load_on;
    uint32_t t_chg_cmd;        /* time the switch command last changed      */

    /* faults */
    uint8_t  active[F_COUNT];  /* 1 = active now (after debounce)           */
    uint16_t deb[F_COUNT];     /* debounce counters (ticks)                 */
    uint32_t hold_until[F_COUNT]; /* timed faults: active until this time   */
    uint32_t latched;          /* DANGER latch, bit (code - 20)             */
    bg_sev_t worst;            /* worst active severity                     */
    uint8_t  worst_code;
    bool     muted;
    uint32_t mute_mask;        /* faults active when mute was pressed       */
    uint32_t t_last_remind;
    uint32_t oc_times[3];      /* last over-current events                  */
    uint8_t  oc_idx;
    bool     deep_override;    /* user accepted a deep-discharged battery   */
    uint8_t  clear_result;     /* 0 none, 1 cleared, 2 refused              */

    /* charge session */
    uint32_t sess_start;
    uint64_t sess_mams;        /* mA*ms put in this session                 */
    int32_t  sess_vpeak;       /* NiMH -dV: highest cell voltage            */
    uint16_t done_deb, restart_deb, ndv_deb;
    bool     float_on;
    uint32_t t_probe;          /* last switch probe                         */
    uint8_t  probe_phase;      /* 0 none, 1 = switch held off to look at charger */
    uint32_t t_low_i;          /* time current fell below "idle"            */
    uint32_t t_session_end;

    /* rate history */
    int16_t  t_hist[HIST_SLOTS], a_hist[HIST_SLOTS];
    uint8_t  t_hist_n, t_hist_i;
    uint32_t t_hist_last;
    uint32_t p_hist[HIST_SLOTS];
    int16_t  dtdt_dc;          /* battery rise rate minus air, dC/min       */
    int32_t  dp_pa;            /* pressure change over last minute          */

    /* other */
    uint16_t lowv_deb, recon_deb;
    uint32_t t_min_tick;       /* statistics minute counter                 */
    bool     ntc2_seen;        /* NTC2 has worked since power-up            */
    bool     stats_dirty;      /* caller should save statistics             */
    int16_t  t_hot, t_cold;    /* hottest / coldest valid battery reading   */
    int32_t  vcell;            /* last battery voltage per cell             */
} bg_ctx_t;

/* dip_chem/dip_cells/dip_long: from the DIP switch. dip_cells == 0 means
 * "use the values saved in cfg". stats may be NULL. */
void protect_init(bg_ctx_t *c, const bg_config_t *cfg, bg_stats_t *stats,
                  uint8_t dip_chem, uint8_t dip_cells, bool dip_long, uint32_t now_ms);

/* Call every BG_TICK_MS. */
void protect_step(bg_ctx_t *c, const bg_inputs_t *in, bg_outputs_t *out, uint32_t now_ms);

/* Long press / console "clear": unlatch every DANGER whose cause is gone.
 * Returns the number of latches still set (0 = all cleared). */
int protect_clear(bg_ctx_t *c, const bg_inputs_t *in);

void protect_mute(bg_ctx_t *c);

bg_sev_t    protect_severity(uint8_t code);
const char *protect_fault_name(uint8_t code);
const char *protect_state_name(bg_state_t st);

/* Charge-current limit in mA for the present conditions (0 = no limit known). */
int32_t protect_imax_ma(const bg_ctx_t *c, int16_t t_cold_dc);
/* true when the charger (seen with the switch OPEN) is high enough to close
 * the switch on: at least 95 % of the battery voltage. */
bool protect_charger_ok(const bg_inputs_t *in);

#endif
