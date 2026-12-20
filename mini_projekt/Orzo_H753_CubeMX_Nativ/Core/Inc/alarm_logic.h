#ifndef ALARM_LOGIC_H
#define ALARM_LOGIC_H
#include <stdbool.h>
#include <stdint.h>
#include "config.h"

typedef enum {
    ST_PAIRING, ST_DISARMED, ST_PIN, ST_EXIT_DELAY, ST_ARMED, ST_ALARM, ST_LOCKOUT
} AlarmState;

typedef struct {
    AlarmState state, auth_origin, lock_origin;
    uint8_t uid[10], uid_len;
    char entered[5];
    uint8_t pin_len, failures, motion_hits, calibration_samples;
    int32_t ax_sum, ay_sum, az_sum;
    int16_t baseline_x, baseline_y, baseline_z;
    bool baseline_ready;
    uint32_t deadline_ms, lock_until_ms, alarm_count;
} AlarmLogic;

#define PIN_CODE APP_PIN_CODE /* korabbi demo */    /* Oktatási demonstráció - megváltoztatandó! */
#define MOTION_THRESHOLD 5500  /* |dAx|+|dAy|+|dAz|, raw LSB (±2g) */

void alarm_init(AlarmLogic *a);
bool alarm_pair(AlarmLogic *a, const uint8_t *uid, uint8_t len, bool physical_button);
bool alarm_card(AlarmLogic *a, const uint8_t *uid, uint8_t len, uint32_t ms);
void alarm_key(AlarmLogic *a, char key, uint32_t ms);
void alarm_imu(AlarmLogic *a, int16_t x, int16_t y, int16_t z);
void alarm_sensor_failure(AlarmLogic *a);
void alarm_tick(AlarmLogic *a, uint32_t ms);
const char *alarm_state_name(AlarmState state);
#endif
