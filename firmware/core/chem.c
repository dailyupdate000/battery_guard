/*
 * chem.c -- battery chemistry profiles.
 *
 * Every voltage is PER CELL; the engine multiplies by the cell count.
 *   "cell" for lead-acid = one 2 V cell: a 12 V battery has 6 cells,
 *   a 24 V bank 12 cells, a 72 V bank (6 x 12 V) 36 cells.
 *
 * The numbers are conservative mid-points of the manufacturer documents
 * listed in docs/02_battery_science.md (copies in docs/datasheets/). If your
 * battery's own datasheet says something different, the datasheet wins:
 * use the CUSTOM chemistry (console: "set chem 7" + "set cu.*").
 */
#include "chem.h"

/*                        name            flags
 *  v_max  v_full v_long v_rst v_lrst v_flt v_frst v_pre v_deep v_cut v_rec v_pl taper  tc_uv
 *  t_min t_cold t_warm t_max t_crit t_dis  warm_dv c_max c_cold c_pre c_term ah%  dtdt_done dtdt_alarm ndv */
static const bg_chem_t k_chem[CHEM_COUNT] = {
    [CHEM_LI_ION] = { "Li-ion", CHF_LITHIUM,
        4250, 4200, 4100, 4050, 3950,    0,    0, 3000, 2000, 3000, 3400, 1000, 50,     0,
           0,  100,  400,  450,  600,  600,  100,   50,   25,   10,   50, 130,  0, 10, 0 },
    [CHEM_LIFEPO4] = { "LiFePO4", CHF_LITHIUM,
        3750, 3600, 3450, 3350, 3300,    0,    0, 2500, 2000, 2800, 3200, 1000, 50,     0,
           0,  100,  400,  450,  600,  600,   50,  100,   20,   10,   50, 130,  0, 10, 0 },
    [CHEM_LEAD_AGM] = { "Lead AGM", CHF_LEAD,
        2600, 2450, 2450, 2100, 2100, 2275, 2200,    0,    0, 1940, 2100, 1500, 100, -4000,
        -150, -400, 1000,  450,  550,  550,    0,   25,   25,    0,   20, 150,  0, 10, 0 },
    [CHEM_LEAD_FLOODED] = { "Lead flooded", CHF_LEAD | CHF_SPILL,
        2650, 2450, 2450, 2100, 2100, 2250, 2170,    0,    0, 1940, 2100, 1500, 100, -3000,
        -150, -400, 1000,  450,  550,  550,    0,   25,   25,    0,   20, 150,  0, 10, 0 },
    [CHEM_LEAD_GEL] = { "Lead gel", CHF_LEAD,
        2500, 2350, 2350, 2100, 2100, 2250, 2180,    0,    0, 1940, 2100, 1500, 100, -4000,
        -150, -400, 1000,  450,  550,  550,    0,   20,   20,    0,   20, 150,  0, 10, 0 },
    [CHEM_NIMH] = { "NiMH/NiCd", CHF_NIMH,
        1700, 1600, 1600,    0,    0,    0,    0, 1000,    0, 1000, 1200,  500,  0,     0,
           0,  100, 1000,  450,  550,  600,    0,  100,   30,   10,    0, 150, 10, 30, 10 },
    [CHEM_LTO] = { "LTO", CHF_LITHIUM | CHF_UNVERIFIED,
        2900, 2800, 2700, 2650, 2550,    0,    0, 1800, 1500, 1800, 2200, 1000, 50,     0,
        -200,    0,  450,  550,  650,  650,   50,  100,   30,   10,   50, 130,  0, 10, 0 },
    [CHEM_CUSTOM] = { "Custom", CHF_LITHIUM,   /* replaced at run time */
        4250, 4200, 4100, 4050, 3950,    0,    0, 3000, 2000, 3000, 3400, 1000, 50,     0,
           0,  100,  400,  450,  600,  600,  100,   50,   20,   10,   50, 130,  0, 10, 0 },
};

const bg_chem_t *chem_get(uint8_t id, const bg_config_t *cfg, bg_chem_t *scratch)
{
    if (id >= CHEM_COUNT) return &k_chem[CHEM_LI_ION];
    if (id != CHEM_CUSTOM || cfg == 0 || scratch == 0) return &k_chem[id];

    /* CUSTOM: Li-ion behaviour (no float, no trickle) with the user's levels.
     * Values the user left at 0 keep the Li-ion default. */
    *scratch = k_chem[CHEM_CUSTOM];
    if (cfg->cu_v_full)    { scratch->v_full = cfg->cu_v_full; scratch->v_long = cfg->cu_v_full; }
    if (cfg->cu_v_max)       scratch->v_max = cfg->cu_v_max;
    if (cfg->cu_v_restart) { scratch->v_restart = cfg->cu_v_restart; scratch->v_long_restart = cfg->cu_v_restart; }
    if (cfg->cu_v_cutoff)  { scratch->v_cutoff = cfg->cu_v_cutoff;
                             scratch->v_precharge = cfg->cu_v_cutoff;
                             scratch->v_reconnect = (uint16_t)(cfg->cu_v_cutoff + cfg->cu_v_cutoff / 10u);
                             scratch->v_deep = (uint16_t)(cfg->cu_v_cutoff * 2u / 3u); }
    if (cfg->cu_t_min || cfg->cu_t_max) {
        scratch->t_chg_min = cfg->cu_t_min;
        scratch->t_cold    = cfg->cu_t_min;            /* no reduced-current zone */
        scratch->t_chg_max = cfg->cu_t_max;
        scratch->t_warm    = cfg->cu_t_max;            /* no warm reduction       */
        scratch->t_crit    = (int16_t)(cfg->cu_t_max + 150);
        scratch->t_dis_max = scratch->t_crit;
    }
    if (cfg->cu_c_max_x100) scratch->c_max_x100 = cfg->cu_c_max_x100;
    scratch->name = "Custom";
    return scratch;
}

static int16_t eff_temp(int16_t t_dc)
{
    if (t_dc == BG_TEMP_NONE) return 200;
    /* Compensation is clamped to 0..40 degC: outside that range the charge
     * is stopped by the temperature limits anyway, and an unclamped slope
     * would ask for dangerous voltages in deep cold. */
    if (t_dc < 0)   return 0;
    if (t_dc > 400) return 400;
    return t_dc;
}

/* microvolt/degC/cell * (t - 20 degC); t in dC -> result in mV.
 * Reference 20 degC: Yuasa NP manual and Panasonic VRLA handbook state
 * their charge voltages at 20 degC (docs/datasheets/FACTS.md). */
static int32_t tcomp_mv(const bg_chem_t *c, int16_t t_dc)
{
    int32_t dt_dc = (int32_t)eff_temp(t_dc) - 200;
    return ((int32_t)c->tc_uv * dt_dc) / 10000;     /* uV*dC/10 -> uV, /1000 -> mV */
}

int32_t chem_target_mv(const bg_chem_t *c, bool longlife, int16_t t_dc)
{
    int32_t v = longlife ? c->v_long : c->v_full;
    v += tcomp_mv(c, t_dc);
    if (c->warm_dv && t_dc != BG_TEMP_NONE && t_dc > c->t_warm)
        v -= c->warm_dv;
    if (v > (int32_t)c->v_max - 10) v = (int32_t)c->v_max - 10;   /* never at the trip level */
    return v;
}

int32_t chem_float_mv(const bg_chem_t *c, int16_t t_dc)
{
    if (!c->v_float) return 0;
    return (int32_t)c->v_float + tcomp_mv(c, t_dc);
}

int32_t chem_restart_mv(const bg_chem_t *c, bool longlife)
{
    return longlife ? c->v_long_restart : c->v_restart;
}
