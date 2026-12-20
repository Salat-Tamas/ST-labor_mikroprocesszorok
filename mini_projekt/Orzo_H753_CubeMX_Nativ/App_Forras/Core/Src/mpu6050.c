#include "mpu6050.h"
#include "hw.h"
#define MPU_ADDR 0x68u
bool mpu6050_init(void) {
    uint8_t id=0;
    if (!hw_i2c_read(MPU_ADDR,0x75u,&id,1u) || id != 0x68u) return false;
    if (!hw_i2c_write(MPU_ADDR,0x6Bu,0x00u)) return false; /* wake */
    hw_delay_ms(100);
    if (!hw_i2c_write(MPU_ADDR,0x1Cu,0x00u)) return false; /* ±2g */
    return hw_i2c_write(MPU_ADDR,0x1Au,0x03u);             /* DLPF */
}
bool mpu6050_accel(int16_t *x, int16_t *y, int16_t *z) {
    uint8_t d[6];
    if (!hw_i2c_read(MPU_ADDR,0x3Bu,d,6u)) return false;
    *x=(int16_t)((uint16_t)d[0]<<8|d[1]);
    *y=(int16_t)((uint16_t)d[2]<<8|d[3]);
    *z=(int16_t)((uint16_t)d[4]<<8|d[5]);
    return true;
}
