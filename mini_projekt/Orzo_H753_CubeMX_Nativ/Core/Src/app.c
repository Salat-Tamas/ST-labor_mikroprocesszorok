/* HAL/CubeMX alkalmazasi belepesi pontok az STM32H753ZI-hez. */
#include "app.h"
#include "alarm_logic.h"
#include "hw.h"
#include "keypad.h"
#include "mpu6050.h"
#include "rc522.h"
#include "display_5641as.h"
#include "config.h"
#include <stdbool.h>
#include <stdint.h>

#if APP_USE_5641AS
extern TIM_HandleTypeDef htim6;
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance==TIM6) display_mux_tick();
}
#endif

static AlarmLogic a;
static bool rfid_ok, imu_ok;
static uint32_t last_imu,last_rfid,last_key,last_retry,last_card_seen,last_display;
static uint8_t prev_uid[10], prev_len, imu_failures;
static AlarmState prev_state;

static void show_uid(const uint8_t *uid,uint8_t len) {
    hw_uart_text("UID=");
    for(uint8_t i=0;i<len;i++) {
        hw_uart_hex(uid[i]);
        if (i+1u<len) hw_uart_text(":");
    }
    hw_uart_text("\r\n");
}
static void led_status(uint32_t ms) {
    bool fast=(ms/150u)%2u==0u,slow=(ms/700u)%2u==0u;
    switch(a.state) {
    case ST_PAIRING:   hw_leds(false,slow,false); break;
    case ST_DISARMED:  hw_leds(true,false,false); break;
    case ST_PIN:       hw_leds(false,fast,false); break;
    case ST_EXIT_DELAY:hw_leds(false,slow,false); break;
    case ST_ARMED:     hw_leds(slow,false,false); break;
    case ST_ALARM:     hw_leds(false,false,fast); break;
    case ST_LOCKOUT:   hw_leds(false,false,true); break;
    default:          hw_leds(false,false,false); break;
    }
}
void App_Init(void) {
    hw_init();
    display_init();
#if APP_USE_5641AS
    if (HAL_TIM_Base_Start_IT(&htim6)!=HAL_OK) {
        hw_uart_text("TIM6 HIBA\r\n");
        while(1) { hw_leds(false,false,true); }
    }
#endif
    hw_delay_ms(100u);
    hw_uart_text("\r\nSTM32H753 ORZO / RFID + PIN + IMU v2\r\n");
    hw_uart_text("B1+RFID parositas. PIN: " APP_PIN_CODE "# (csak demo)\r\n");
    alarm_init(&a);
    rfid_ok=rc522_init();
    imu_ok=mpu6050_init();
    hw_uart_text(rfid_ok?"RC522: OK\r\n":"RC522: NINCS / SPI hiba\r\n");
    hw_uart_text(imu_ok?"MPU6050: OK\r\n":"MPU6050: NINCS / I2C hiba\r\n");
    last_imu=last_rfid=last_key=last_retry=last_display=hw_millis();
    last_card_seen=0u;
    prev_len=imu_failures=0u;
    prev_state=a.state;
}
void App_Loop(void) {
    uint32_t now=hw_millis();
    if ((uint32_t)(now-last_key)>=10u) {
        last_key=now;
        char key=keypad_poll(now);
        if (key) {
            hw_uart_text(key=='#'?"KEY: ENTER\r\n":key=='*'?"KEY: CLEAR\r\n":"KEY: *\r\n");
            alarm_key(&a,key,now);
        }
    }
    if (imu_ok && (uint32_t)(now-last_imu)>=50u) {
        last_imu=now;
        int16_t x=0,y=0,z=0;
        if (mpu6050_accel(&x,&y,&z)) {
            imu_failures=0u;
            alarm_imu(&a,x,y,z);
        } else if (++imu_failures>=5u) {
            imu_ok=false;
            alarm_sensor_failure(&a);
            hw_uart_text("MPU6050 kapcsolat megszakadt\r\n");
        }
    }
    if (rfid_ok && (uint32_t)(now-last_rfid)>=150u) {
        last_rfid=now;
        uint8_t uid[10]={0},len=0u;
        if (rc522_uid(uid,&len)) {
            bool repeated=(len==prev_len && (uint32_t)(now-last_card_seen)<1500u);
            if(repeated) for(uint8_t i=0;i<len;i++) if(uid[i]!=prev_uid[i]) repeated=false;
            if (!repeated) {
                show_uid(uid,len);
                if (a.state==ST_PAIRING) {
                    if (alarm_pair(&a,uid,len,hw_user_button()))
                        hw_uart_text("Kartya parositva (RAM)\r\n");
                    else
                        hw_uart_text("Parositashoz B1-et tartsd nyomva\r\n");
                } else if (alarm_card(&a,uid,len,now))
                    hw_uart_text("RFID OK. PIN + #\r\n");
                else
                    hw_uart_text("Elutasitott kartya / allapot\r\n");
            }
            for(uint8_t i=0;i<len;i++) prev_uid[i]=uid[i];
            prev_len=len;
            last_card_seen=now;
        }
    }
    if ((uint32_t)(now-last_retry)>=2500u) {
        last_retry=now;
        if (!rfid_ok) {
            rfid_ok=rc522_init();
            if (rfid_ok) hw_uart_text("RC522 ujra csatlakozott\r\n");
        }
        if (!imu_ok) {
            imu_ok=mpu6050_init();
            if (imu_ok) { imu_failures=0u; hw_uart_text("MPU6050 ujra csatlakozott\r\n"); }
        }
    }
    alarm_tick(&a,now);
    if (!imu_ok && a.state==ST_EXIT_DELAY) alarm_sensor_failure(&a);
    led_status(now);
    if((uint32_t)(now-last_display)>=100u) {
        last_display=now;
        display_show_state(&a,now);
    }
    if(a.state!=prev_state) {
        hw_uart_text("STATE: "); hw_uart_text(alarm_state_name(a.state)); hw_uart_text("\r\n");
        if(a.state==ST_ALARM) hw_uart_text("!!! MOZGAS / IMU HIBA !!!\r\n");
        prev_state=a.state;
    }
}
