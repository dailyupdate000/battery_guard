/* chem.h -- battery chemistry profiles. See docs/02_battery_science.md for the
 * source of every number (manufacturer documents in docs/datasheets/). */
#ifndef CHEM_H
#define CHEM_H
#include "bg_types.h"

/* Returns the profile for id. For CHEM_CUSTOM the profile is built in *scratch
 * from the Li-ion profile plus the user's values in cfg. Never NULL: an
 * invalid id returns the Li-ion profile (the caller flags F_CONFIG). */
const bg_chem_t *chem_get(uint8_t id, const bg_config_t *cfg, bg_chem_t *scratch);

/* End-of-charge target per cell (mV) for the battery temperature t_dc:
 * long-life or 100 %, lead-acid temperature compensation, lithium warm
 * reduction. t_dc == BG_TEMP_NONE means "unknown": 25 degC is used. */
int32_t chem_target_mv(const bg_chem_t *c, bool longlife, int16_t t_dc);

/* Lead-acid float target per cell with temperature compensation. */
int32_t chem_float_mv(const bg_chem_t *c, int16_t t_dc);

/* Restart level per cell after DONE (0 = never restart automatically). */
int32_t chem_restart_mv(const bg_chem_t *c, bool longlife);

#endif
