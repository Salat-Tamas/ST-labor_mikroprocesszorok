/* STM32H753ZI HAL hardverretege - az eredeti felhasznaloi bekotes.
 * SPI1 PA5/PA6/PB5, CS PD14, RST PD13
 * I2C1 PB8/PB9, USART3 PD8/PD9 (ST-LINK VCP)
 * 4x4 billentyuzet: PF2..PF5 sor, PG0..PG3 oszlop
 * Nucleo LED-ek: LD1 PB0, LD2 PE1, LD3 PB14; B1 PC13
 */
#include "hw.h"
#include <stddef.h>
extern SPI_HandleTypeDef hspi1;
extern I2C_HandleTypeDef hi2c1;
extern UART_HandleTypeDef huart3;

void hw_init(void) {
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_14, GPIO_PIN_SET); /* RC522 CS - nem kivalasztott */
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_13, GPIO_PIN_SET); /* RC522 RST */
    for (uint8_t r=2u;r<=5u;r++)
        HAL_GPIO_WritePin(GPIOF, (uint16_t)(1u<<r), GPIO_PIN_SET);
    hw_leds(false, false, false);
}
uint32_t hw_millis(void) { return HAL_GetTick(); }
void hw_delay_ms(uint32_t ms) { HAL_Delay(ms); }
void hw_leds(bool green, bool yellow, bool red) {
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, green ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOE, GPIO_PIN_1, yellow ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, red ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
bool hw_user_button(void) {
    return HAL_GPIO_ReadPin(GPIOC,GPIO_PIN_13)==GPIO_PIN_SET;
}
void hw_uart_text(const char *text) {
    if (!text) return;
    while (*text) {
        uint8_t c=(uint8_t)*text++;
        if (HAL_UART_Transmit(&huart3,&c,1u,20u)!=HAL_OK) break;
    }
}
void hw_uart_hex(uint8_t byte) {
    static const char h[]="0123456789ABCDEF";
    uint8_t chars[2]={(uint8_t)h[byte>>4],(uint8_t)h[byte&15u]};
    (void)HAL_UART_Transmit(&huart3,chars,2u,20u);
}
uint8_t hw_spi_byte(uint8_t x) {
    uint8_t r=0xFFu;
    if (HAL_SPI_TransmitReceive(&hspi1,&x,&r,1u,20u)!=HAL_OK) return 0xFFu;
    return r;
}
void hw_rfid_cs(bool selected) {
    HAL_GPIO_WritePin(GPIOD,GPIO_PIN_14,selected?GPIO_PIN_RESET:GPIO_PIN_SET);
}
bool hw_i2c_write(uint8_t addr, uint8_t reg, uint8_t data) {
    return HAL_I2C_Mem_Write(&hi2c1,(uint16_t)(addr<<1u),reg,
        I2C_MEMADD_SIZE_8BIT,&data,1u,50u)==HAL_OK;
}
bool hw_i2c_read(uint8_t addr,uint8_t reg,uint8_t *data,uint8_t len) {
    if (!data || len==0u) return false;
    return HAL_I2C_Mem_Read(&hi2c1,(uint16_t)(addr<<1u),reg,
        I2C_MEMADD_SIZE_8BIT,data,len,50u)==HAL_OK;
}
void hw_keypad_row(uint8_t row) {
    /* Inaktiv sorok HIGH; az aktualis sor LOW. */
    const uint16_t all=GPIO_PIN_2|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5;
    HAL_GPIO_WritePin(GPIOF,all,GPIO_PIN_SET);
    if (row<4u) HAL_GPIO_WritePin(GPIOF,(uint16_t)(1u<<(row+2u)),GPIO_PIN_RESET);
}
bool hw_keypad_col(uint8_t col) {
    if(col>3u) return false;
    return HAL_GPIO_ReadPin(GPIOG,(uint16_t)(1u<<col))==GPIO_PIN_SET;
}
