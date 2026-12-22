/* app.h -- glue between the hardware (hal.h) and the portable engine. */
#ifndef APP_H
#define APP_H
#include "bg_types.h"
#include "protect.h"
#include "motion.h"
#include "bme280.h"
#include "mpu6050.h"

typedef struct {
    bg_config_t cfg;
    bg_stats_t  stats;
    bg_ctx_t    ctx;
    bg_inputs_t in;
    bg_outputs_t out;
    motion_t    mot;
    bme280_t    bme;
    mpu6050_t   mpu;
    uint16_t    raw[6];          /* last ADC readings (console "raw")     */
    uint16_t    ioff_raw;        /* current amplifier zero                */
    uint16_t    dip;             /* DIP switch at start-up                */
    uint8_t     dip_chem, dip_cells;
    bool        dip_long;
    uint32_t    t_fast, t_tick, t_env, t_save;
    uint32_t    saved_latched;
    /* button */
    bool        btn_prev;
    uint32_t    btn_t0;
    bool        btn_long_sent;
    bool        ev_short, ev_long;
    uint32_t    cli_ok_count;
} app_t;

extern app_t g_app;

void app_defaults(bg_config_t *cfg);
void app_init(void);
void app_poll(void);            /* call forever from main()            */
void app_reconfigure(void);     /* after a configuration change        */
void app_save_config(void);

/* DIP switch decoding: bits 0-2 chemistry, 3-8 cell count, 9 long-life */
void app_decode_dip(uint16_t dip, uint8_t *chem, uint8_t *cells, bool *longlife);

#endif
