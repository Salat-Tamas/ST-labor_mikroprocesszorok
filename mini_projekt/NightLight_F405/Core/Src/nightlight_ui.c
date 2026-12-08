#include "nightlight_ui.h"
#include "OLED.h"
#include <stdio.h>
static void line(uint8_t y, char *message) {
    OLED_SetCursor(0u, y);
    OLED_WriteString(message, Font_7x10, White);
}
void NightLightUI_Init(void) { OLED_Init(); }
void NightLightUI_Draw(const NightLight *nl, uint32_t now100ms) {
    char text[24];
    const char *mode = nl->mode == NIGHTLIGHT_AUTO ? "AUTO" :
                       nl->mode == NIGHTLIGHT_MANUAL ? "MANUAL" : "OFF";
    OLED_Fill(Black);
    line(0, "NIGHT LIGHT F405");
    snprintf(text, sizeof(text), "%s / %s", mode,
             nl->sensor_ok ? (nl->is_dark ? "DARK" : "DAY") : "NO SENSOR");
    line(10, text);
    if (nl->sensor_ok)
        snprintf(text, sizeof(text), "Light:%5u", (unsigned)nl->ch0_filtered);
    else
        snprintf(text, sizeof(text), "Light: ---");
    line(20, text);
    snprintf(text, sizeof(text), "PIR:%s PWM:%3u%%",
             nl->pir_active ? "ON " : "OFF", (unsigned)nl->output_percent);
    line(30, text);
    uint32_t warm = NightLight_WarmupRemaining(nl, now100ms);
    if (warm != 0u)
        snprintf(text, sizeof(text), "PIR warmup: %2lus",
                 (unsigned long)((warm + 9u)/10u));
    else
        snprintf(text, sizeof(text), "Hold:%2lus IR:%4u",
                 (unsigned long)((NightLight_HoldRemaining(nl, now100ms) + 9u)/10u),
                 (unsigned)nl->ch1_raw);
    line(40, text);
    snprintf(text, sizeof(text), "Motion events:%lu",
             (unsigned long)nl->event_count);
    line(50, text);
    OLED_UpdateScreen();
}
