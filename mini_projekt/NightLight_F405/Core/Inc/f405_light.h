#ifndef F405_LIGHT_H
#define F405_LIGHT_H
#include "stm32f4xx_hal.h"
#include <stdint.h>
HAL_StatusTypeDef F405Light_Init(I2C_HandleTypeDef *bus);
HAL_StatusTypeDef F405Light_Read(I2C_HandleTypeDef *bus, uint16_t *ch0, uint16_t *ch1);
#endif
