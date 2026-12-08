#include "nightlight.h"
void NightLight_Init(NightLight *nl, uint32_t now100ms) {
    *nl = (NightLight){0};
    nl->mode = NIGHTLIGHT_AUTO;
    nl->startup_tick = now100ms;
}
void NightLight_NextMode(NightLight *nl) {
    nl->mode = (NightLightMode)(((unsigned)nl->mode + 1u) % 3u);
    nl->hold_until_tick = 0u;
}
void NightLight_OnSample(NightLight *nl, uint16_t ch0, uint16_t ch1) {
    nl->ch0_raw = ch0;
    nl->ch1_raw = ch1;
    if (!nl->sensor_ok) nl->ch0_filtered = ch0;
    else nl->ch0_filtered = (uint16_t)(((uint32_t)nl->ch0_filtered * 3u + ch0) / 4u);
    nl->sensor_ok = true;
    if (nl->is_dark) {
        if (nl->ch0_filtered >= NL_LIGHT_THRESHOLD + NL_LIGHT_HYSTERESIS)
            nl->is_dark = false;
    } else if (nl->ch0_filtered <= NL_LIGHT_THRESHOLD - NL_LIGHT_HYSTERESIS)
        nl->is_dark = true;
}
void NightLight_OnSensorError(NightLight *nl) {
    nl->sensor_ok = false;
    nl->is_dark = false;
    nl->hold_until_tick = 0u;
}
uint32_t NightLight_WarmupRemaining(const NightLight *nl, uint32_t now100ms) {
    uint32_t elapsed = now100ms - nl->startup_tick;
    return elapsed >= NL_PIR_WARMUP_TICKS ? 0u : NL_PIR_WARMUP_TICKS - elapsed;
}
uint32_t NightLight_HoldRemaining(const NightLight *nl, uint32_t now100ms) {
    return nl->hold_until_tick > now100ms ? nl->hold_until_tick - now100ms : 0u;
}
void NightLight_Tick(NightLight *nl, uint32_t now100ms, bool pir_level) {
    if (pir_level) {
        if (nl->pir_high_samples < 2u) nl->pir_high_samples++;
    } else nl->pir_high_samples = 0u;
    nl->pir_active = (nl->pir_high_samples >= 2u);
    if (!nl->pir_active) nl->pir_event_counted = false;
    if (nl->mode == NIGHTLIGHT_AUTO && nl->sensor_ok && nl->is_dark &&
        NightLight_WarmupRemaining(nl, now100ms) == 0u) {
        if (nl->pir_active) {
            nl->hold_until_tick = now100ms + NL_MOTION_HOLD_TICKS;
            if (!nl->pir_event_counted) {
                nl->event_count++;
                nl->pir_event_counted = true;
            }
        }
    } else nl->hold_until_tick = 0u;
}
void NightLight_ComputeTarget(NightLight *nl, uint32_t now100ms) {
    if (nl->mode == NIGHTLIGHT_OFF) nl->target_percent = 0u;
    else if (nl->mode == NIGHTLIGHT_MANUAL) nl->target_percent = 70u;
    else if (!nl->sensor_ok || !nl->is_dark ||
             NightLight_WarmupRemaining(nl, now100ms) != 0u ||
             (!nl->pir_active && NightLight_HoldRemaining(nl, now100ms) == 0u))
        nl->target_percent = 0u;
    else {
        uint32_t darkness = nl->ch0_filtered < NL_LIGHT_THRESHOLD ?
            (NL_LIGHT_THRESHOLD - nl->ch0_filtered) : 0u;
        uint32_t percent = 20u + (darkness * 80u) / NL_LIGHT_THRESHOLD;
        nl->target_percent = (uint8_t)(percent > 100u ? 100u : percent);
    }
}
void NightLight_FadeStep(NightLight *nl) {
    if (nl->output_percent < nl->target_percent) {
        uint16_t next = (uint16_t)nl->output_percent + 2u;
        nl->output_percent = (uint8_t)(next > nl->target_percent ? nl->target_percent : next);
    } else if (nl->output_percent > nl->target_percent) {
        int16_t next = (int16_t)nl->output_percent - 2;
        nl->output_percent = (uint8_t)(next < nl->target_percent ? nl->target_percent : next);
    }
}
