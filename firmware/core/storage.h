/*
 * storage.h -- keeps the configuration and the life-span statistics in the
 * MCU's own flash (no EEPROM chip needed).
 *
 * Two flash banks are used in turn ("ping-pong"). Records are appended; when
 * the active bank is full, the newest record of each type is copied to the
 * other (erased) bank and only then is the old bank erased. A power cut at
 * any moment leaves at least one complete copy. Each record has a CRC-16.
 * See docs/03_firmware_guide.md, section "Flash storage".
 */
#ifndef STORAGE_H
#define STORAGE_H
#include "bg_types.h"

#define REC_SIZE      256u
#define REC_CONFIG    1u
#define REC_STATS     2u

/* Fills cfg/stats from flash. Returns bit0 = config found, bit1 = stats found.
 * Missing items are left untouched (the caller sets defaults first). */
int  storage_load(bg_config_t *cfg, bg_stats_t *stats);
bool storage_save_config(const bg_config_t *cfg);
bool storage_save_stats(const bg_stats_t *stats);
bool storage_erase_all(void);

uint16_t crc16_ccitt(const void *data, uint32_t len, uint16_t crc);
uint32_t storage_write_count(void);   /* records written since power-up (tests) */

#endif
