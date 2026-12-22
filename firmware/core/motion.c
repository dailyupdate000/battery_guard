/* motion.c -- see motion.h
 *
 * Impact : |a| far from 1 g (gravity). A battery dropped onto concrete sees
 *          tens of g for a few ms; the MPU-6050 low-pass filter (94 Hz) and
 *          50 Hz sampling see only part of it, so the default threshold is
 *          modest (2.5 g above gravity, console "set shock").
 * Free fall: |a| < 0.3 g. A fall of 11 cm already lasts 150 ms (t = sqrt(2h/g)),
 *          which is far easier to catch at 50 Hz than the impact itself.
 * Tilt   : angle between the gravity vector now and at power-on.
 */
#include "motion.h"
#include "sense.h"

static const int16_t k_cos5[37] = {   /* cos(k * 5 deg) * 1000 */
    1000, 996, 985, 966, 940, 906, 866, 819, 766, 707, 643, 574, 500, 423, 342, 259, 174, 87, 0,
    -87, -174, -259, -342, -423, -500, -574, -643, -707, -766, -819, -866, -906, -940, -966, -985, -996, -1000 };

void motion_init(motion_t *m)
{
    uint8_t *p = (uint8_t *)m;
    for (unsigned i = 0; i < sizeof *m; i++) p[i] = 0;
}

int16_t motion_acos_deg(int32_t c)
{
    if (c >= 1000) return 0;
    if (c <= -1000) return 180;
    for (int k = 0; k < 36; k++) {
        int32_t c0 = k_cos5[k], c1 = k_cos5[k + 1];
        if (c <= c0 && c >= c1) return (int16_t)(k * 5 + ((c0 - c) * 5 + (c0 - c1) / 2) / (c0 - c1));
    }
    return 180;
}

static uint32_t mag(int32_t x, int32_t y, int32_t z)
{
    /* |a| up to 16 g = 16000 mg -> squares up to 7.7e8, fits in uint32 */
    return isqrt32((uint32_t)(x * x) + (uint32_t)(y * y) + (uint32_t)(z * z));
}

void motion_sample(motion_t *m, int32_t x, int32_t y, int32_t z, uint16_t dt_ms)
{
    m->last[0] = x; m->last[1] = y; m->last[2] = z;
    int32_t a = (int32_t)mag(x, y, z);

    if (m->n_ref < MOTION_REF_SAMPLES) {
        m->acc[0] += x; m->acc[1] += y; m->acc[2] += z;
        if (++m->n_ref == MOTION_REF_SAMPLES)
            for (int i = 0; i < 3; i++) m->ref[i] = m->acc[i] / MOTION_REF_SAMPLES;
        return;
    }

    int32_t d = a - 1000;
    if (d < 0) d = -d;
    if (d > m->peak_mg) m->peak_mg = d;

    if (a < 300) {
        m->ff_run_ms = (uint16_t)(m->ff_run_ms + dt_ms);
        if (m->ff_run_ms > m->ff_max_ms) m->ff_max_ms = m->ff_run_ms;
    } else m->ff_run_ms = 0;

    /* tilt only when the battery is roughly at rest (0.8 .. 1.2 g) */
    if (a > 800 && a < 1200) {
        int32_t r = (int32_t)mag(m->ref[0], m->ref[1], m->ref[2]);
        if (r > 0) {
            int64_t dot = (int64_t)x * m->ref[0] + (int64_t)y * m->ref[1] + (int64_t)z * m->ref[2];
            int32_t c = (int32_t)(dot * 1000 / ((int64_t)a * r));
            m->tilt_deg = motion_acos_deg(c);
        }
    }
}

void motion_take(motion_t *m, int32_t *peak_mg, uint16_t *freefall_ms, int16_t *tilt_deg)
{
    *peak_mg = m->peak_mg;
    *freefall_ms = m->ff_max_ms;
    *tilt_deg = m->tilt_deg;
    m->peak_mg = 0;
    m->ff_max_ms = m->ff_run_ms;
}
