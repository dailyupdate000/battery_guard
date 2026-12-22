/* mpu6050.c -- see mpu6050.h
 *
 * Register use (RM-MPU-6000A-00):
 *   0x75 WHO_AM_I     reads 0x68 (also on AD0 = 1 boards: it is the
 *                     upper 6 bits of the address, not the address itself)
 *   0x6B PWR_MGMT_1   0x00 = wake up, internal 8 MHz oscillator
 *   0x6C PWR_MGMT_2   0x07 = gyro X, Y, Z standby (saves ~3 mA)
 *   0x1A CONFIG       DLPF_CFG = 2 -> accelerometer bandwidth 94 Hz
 *   0x1C ACCEL_CONFIG AFS_SEL = 3 (bits 4:3) -> +-16 g, 2048 LSB/g
 *   0x3B..0x40        ACCEL_XOUT_H .. ACCEL_ZOUT_L, big-endian int16
 * Some clone boards carry an MPU-6500 / MPU-9250 (WHO_AM_I 0x70 / 0x71);
 * their accelerometer registers are the same, so those IDs are accepted.
 */
#include "mpu6050.h"
#include "hal.h"

static bool wr(uint8_t addr, uint8_t reg, uint8_t val)
{
    uint8_t b[2] = { reg, val };
    return hal_i2c_write(addr, b, 2);
}

bool mpu6050_init(mpu6050_t *d)
{
    static const uint8_t addrs[2] = { 0x68, 0x69 };
    d->addr = 0;
    for (int i = 0; i < 2; i++) {
        uint8_t id = 0;
        if (!hal_i2c_read_reg(addrs[i], 0x75, &id, 1)) continue;
        if (id != 0x68 && id != 0x70 && id != 0x71) continue;
        d->addr = addrs[i];
        break;
    }
    if (!d->addr) return false;
    bool ok = wr(d->addr, 0x6B, 0x00) && wr(d->addr, 0x6C, 0x07) &&
              wr(d->addr, 0x1A, 0x02) && wr(d->addr, 0x1C, 3u << 3);
    if (!ok) d->addr = 0;
    return ok;
}

bool mpu6050_read_mg(mpu6050_t *d, int32_t *x, int32_t *y, int32_t *z)
{
    if (!d->addr) return false;
    uint8_t b[6];
    if (!hal_i2c_read_reg(d->addr, 0x3B, b, 6)) return false;
    int16_t rx = (int16_t)((b[0] << 8) | b[1]);
    int16_t ry = (int16_t)((b[2] << 8) | b[3]);
    int16_t rz = (int16_t)((b[4] << 8) | b[5]);
    /* 2048 LSB per g -> mg = raw * 1000 / 2048 = raw * 125 / 256 */
    *x = (int32_t)rx * 125 / 256;
    *y = (int32_t)ry * 125 / 256;
    *z = (int32_t)rz * 125 / 256;
    return true;
}
