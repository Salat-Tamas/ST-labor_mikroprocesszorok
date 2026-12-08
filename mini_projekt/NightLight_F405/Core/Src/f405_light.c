#include "f405_light.h"
/* TSL2561 at 0x39, as in labor_03/lecture_8_Panel_F405. */
#define TSL_ADDR          (0x39u << 1)
#define TSL_CONTROL       0x80u
#define TSL_TIMING        0x81u
#define TSL_CH0_WORD      0xACu
#define TSL_CH1_WORD      0xAEu
static HAL_StatusTypeDef read_word(I2C_HandleTypeDef *bus, uint8_t reg, uint16_t *value) {
    uint8_t bytes[2] = {0u, 0u};
    HAL_StatusTypeDef rc = HAL_I2C_Mem_Read(bus, TSL_ADDR, reg,
        I2C_MEMADD_SIZE_8BIT, bytes, 2u, 100u);
    if (rc == HAL_OK)
        *value = (uint16_t)((uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8));
    return rc;
}
HAL_StatusTypeDef F405Light_Init(I2C_HandleTypeDef *bus) {
    uint8_t data = 0x03u;
    if (HAL_I2C_IsDeviceReady(bus, TSL_ADDR, 2u, 100u) != HAL_OK)
        return HAL_ERROR;
    if (HAL_I2C_Mem_Write(bus, TSL_ADDR, TSL_CONTROL,
            I2C_MEMADD_SIZE_8BIT, &data, 1u, 100u) != HAL_OK)
        return HAL_ERROR;
    data = 0x02u;
    return HAL_I2C_Mem_Write(bus, TSL_ADDR, TSL_TIMING,
            I2C_MEMADD_SIZE_8BIT, &data, 1u, 100u);
}
HAL_StatusTypeDef F405Light_Read(I2C_HandleTypeDef *bus, uint16_t *ch0, uint16_t *ch1) {
    if (ch0 == 0 || ch1 == 0) return HAL_ERROR;
    if (read_word(bus, TSL_CH0_WORD, ch0) != HAL_OK) return HAL_ERROR;
    return read_word(bus, TSL_CH1_WORD, ch1);
}
