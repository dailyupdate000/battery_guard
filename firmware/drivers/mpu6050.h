/* mpu6050.h -- InvenSense MPU-6050 accelerometer (gyro not used, kept in
 * standby). Register map: RM-MPU-6000A-00, copy in docs/datasheets/. */
#ifndef MPU6050_H
#define MPU6050_H
#include <stdint.h>
#include <stdbool.h>

typedef struct { uint8_t addr; } mpu6050_t;    /* 0 = not found */

bool mpu6050_init(mpu6050_t *d);               /* probes 0x68 then 0x69 */
/* acceleration in milli-g (range +-16 g, 2048 LSB/g) */
bool mpu6050_read_mg(mpu6050_t *d, int32_t *x, int32_t *y, int32_t *z);

#endif
