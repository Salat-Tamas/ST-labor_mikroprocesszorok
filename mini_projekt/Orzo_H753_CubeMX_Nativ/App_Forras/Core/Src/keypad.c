#include "keypad.h"
#include "hw.h"
char keypad_poll(uint32_t now_ms) {
    static const char map[4][4] = {
        {'1','2','3','A'}, {'4','5','6','B'},
        {'7','8','9','C'}, {'*','0','#','D'}
    };
    static char previous_raw, stable;
    static uint32_t last_change_ms;
    char raw = 0;
    for (uint8_t row=0; row<4; ++row) {
        hw_keypad_row(row);
        for (volatile uint32_t settle=0; settle<300; ++settle) { }
        for (uint8_t col=0; col<4; ++col) {
            if (!hw_keypad_col(col)) {
                raw = map[row][col];
                break;
            }
        }
        if (raw != 0) break;
    }
    hw_keypad_row(255u); /* all high */
    if (raw != previous_raw) {
        previous_raw=raw;
        last_change_ms=now_ms;
    }
    if (raw != stable && (uint32_t)(now_ms-last_change_ms)>=30u) {
        stable=raw;
        return raw;
    }
    return 0;
}
