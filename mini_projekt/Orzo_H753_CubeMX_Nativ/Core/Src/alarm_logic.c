#include "alarm_logic.h"

static bool due(uint32_t now, uint32_t deadline) {
    return (int32_t)(now - deadline) >= 0;
}
static int32_t absi(int32_t a) { return a < 0 ? -a : a; }
static void baseline_reset(AlarmLogic *a) {
    a->baseline_ready = false;
    a->calibration_samples = 0;
    a->ax_sum = a->ay_sum = a->az_sum = 0;
    a->motion_hits = 0;
}
void alarm_init(AlarmLogic *a) {
    *a = (AlarmLogic){0};
    a->state = ST_PAIRING;
}
bool alarm_pair(AlarmLogic *a, const uint8_t *uid, uint8_t len, bool physical_button) {
    if (!physical_button || a->state != ST_PAIRING || !uid || len == 0 || len > 10)
        return false;
    for (uint8_t i = 0; i < len; ++i) a->uid[i] = uid[i];
    a->uid_len = len;
    a->state = ST_DISARMED;
    return true;
}
bool alarm_card(AlarmLogic *a, const uint8_t *uid, uint8_t len, uint32_t ms) {
    if (!uid || a->uid_len == 0 || len != a->uid_len) return false;
    uint8_t diff = 0;
    for (uint8_t i = 0; i < len; ++i) diff |= (uint8_t)(a->uid[i] ^ uid[i]);
    if (diff != 0 || a->state == ST_LOCKOUT || a->state == ST_PIN ||
        a->state == ST_EXIT_DELAY) return false;
    if (a->state != ST_DISARMED && a->state != ST_ARMED && a->state != ST_ALARM)
        return false;
    a->auth_origin = a->state;
    a->state = ST_PIN;
    a->pin_len = 0;
    a->entered[0] = 0;
    a->deadline_ms = ms + 15000u;
    return true;
}
void alarm_key(AlarmLogic *a, char key, uint32_t ms) {
    if (a->state != ST_PIN) return;
    if (key == '*') {
        a->pin_len = 0;
        a->entered[0] = 0;
    } else if (key >= '0' && key <= '9') {
        if (a->pin_len < 4) {
            a->entered[a->pin_len++] = key;
            a->entered[a->pin_len] = 0;
        }
    } else if (key == '#') {
        const char correct[5] = PIN_CODE;
        bool pass = a->pin_len == 4;
        for (uint8_t i = 0; i < 4; ++i)
            if (a->entered[i] != correct[i]) pass = false;
        a->pin_len = 0;
        a->entered[0] = 0;
        if (pass) {
            a->failures = 0;
            if (a->auth_origin == ST_DISARMED) {
                a->state = ST_EXIT_DELAY;
                a->deadline_ms = ms + 5000u;
                baseline_reset(a);
            } else {
                a->state = ST_DISARMED;
                baseline_reset(a);
            }
        } else {
            a->failures++;
            if (a->failures >= 3) {
                a->lock_origin = a->auth_origin;
                a->state = ST_LOCKOUT;
                a->lock_until_ms = ms + 30000u;
            } else {
                /* A hibás PIN után új RFID-azonosítás szükséges. */
                a->state = a->auth_origin;
            }
        }
    }
}
void alarm_imu(AlarmLogic *a, int16_t x, int16_t y, int16_t z) {
    bool armed = a->state == ST_ARMED ||
        (a->state == ST_PIN && a->auth_origin == ST_ARMED) ||
        (a->state == ST_LOCKOUT && a->lock_origin == ST_ARMED);
    if (!armed) return;
    if (!a->baseline_ready) {
        a->ax_sum += x; a->ay_sum += y; a->az_sum += z;
        if (++a->calibration_samples >= 20) {
            a->baseline_x = (int16_t)(a->ax_sum / 20);
            a->baseline_y = (int16_t)(a->ay_sum / 20);
            a->baseline_z = (int16_t)(a->az_sum / 20);
            a->baseline_ready = true;
        }
        return;
    }
    int32_t delta = absi((int32_t)x - a->baseline_x) +
                    absi((int32_t)y - a->baseline_y) +
                    absi((int32_t)z - a->baseline_z);
    if (delta > MOTION_THRESHOLD) {
        if (++a->motion_hits >= 3) {
            if (a->state == ST_LOCKOUT) a->lock_origin = ST_ALARM;
            else a->state = ST_ALARM;
            a->alarm_count++;
            a->motion_hits = 0;
        }
    } else a->motion_hits = 0;
}
void alarm_sensor_failure(AlarmLogic *a) {
    if (a->state == ST_ARMED || a->state == ST_EXIT_DELAY ||
        (a->state == ST_PIN && a->auth_origin == ST_ARMED)) {
        a->state = ST_ALARM;
        a->alarm_count++;
    } else if (a->state == ST_LOCKOUT && a->lock_origin == ST_ARMED) {
        a->lock_origin = ST_ALARM;
        a->alarm_count++;
    }
}
void alarm_tick(AlarmLogic *a, uint32_t ms) {
    if (a->state == ST_PIN && due(ms, a->deadline_ms)) {
        a->state = a->auth_origin;
        a->pin_len = 0;
    } else if (a->state == ST_EXIT_DELAY && due(ms, a->deadline_ms)) {
        a->state = ST_ARMED;
        baseline_reset(a);
    } else if (a->state == ST_LOCKOUT && due(ms, a->lock_until_ms)) {
        a->state = a->lock_origin;
        a->failures = 0;
    }
}
const char *alarm_state_name(AlarmState s) {
    switch (s) {
        case ST_PAIRING: return "PAIRING";
        case ST_DISARMED: return "DISARMED";
        case ST_PIN: return "PIN";
        case ST_EXIT_DELAY: return "EXIT_DELAY";
        case ST_ARMED: return "ARMED";
        case ST_ALARM: return "ALARM";
        case ST_LOCKOUT: return "LOCKOUT";
        default: return "UNKNOWN";
    }
}
