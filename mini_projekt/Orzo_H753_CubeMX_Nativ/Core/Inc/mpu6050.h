#ifndef MPU6050_H
#define MPU6050_H
#include <stdint.h>
#include <stdbool.h>
bool mpu6050_init(void);
bool mpu6050_accel(int16_t *x, int16_t *y, int16_t *z);
#endif
