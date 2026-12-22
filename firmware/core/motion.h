/* motion.h -- impact, free-fall and tilt from accelerometer samples (pure
 * logic, PC-tested). Samples come every 20 ms from the MPU-6050 in milli-g. */
#ifndef MOTION_H
#define MOTION_H
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    int32_t  ref[3];         /* "up" direction learnt at power-on (mg)      */
    int32_t  acc[3];         /* sum while learning                          */
    uint16_t n_ref;          /* samples summed so far                       */
    int32_t  peak_mg;        /* max | |a| - 1 g | since motion_take()        */
    uint16_t ff_run_ms;      /* current free-fall run                       */
    uint16_t ff_max_ms;      /* longest free-fall since motion_take()        */
    int16_t  tilt_deg;
    int32_t  last[3];
} motion_t;

#define MOTION_REF_SAMPLES 25    /* 0.5 s at 50 Hz */

void    motion_init(motion_t *m);
void    motion_sample(motion_t *m, int32_t x_mg, int32_t y_mg, int32_t z_mg, uint16_t dt_ms);
/* take and reset the peak values (called by the 100 ms tick) */
void    motion_take(motion_t *m, int32_t *peak_mg, uint16_t *freefall_ms, int16_t *tilt_deg);
/* angle in degrees (0..180) for cos(angle) * 1000 */
int16_t motion_acos_deg(int32_t cos_x1000);

#endif
