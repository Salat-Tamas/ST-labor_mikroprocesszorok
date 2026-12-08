#ifndef NIGHTLIGHT_H
#define NIGHTLIGHT_H
#include <stdbool.h>
#include <stdint.h>
typedef enum { NIGHTLIGHT_AUTO=0, NIGHTLIGHT_MANUAL, NIGHTLIGHT_OFF } NightLightMode;
typedef struct {
    NightLightMode mode;
    bool sensor_ok, is_dark, pir_active, pir_event_counted;
    uint8_t pir_high_samples;
    uint16_t ch0_raw, ch1_raw, ch0_filtered;
    uint8_t target_percent, output_percent;
    uint32_t startup_tick, hold_until_tick, event_count;
} NightLight;
#define NL_LIGHT_THRESHOLD        2000u
#define NL_LIGHT_HYSTERESIS       250u
#define NL_PIR_WARMUP_TICKS       600u
#define NL_MOTION_HOLD_TICKS      200u
void NightLight_Init(NightLight *nl, uint32_t now100ms);
void NightLight_NextMode(NightLight *nl);
void NightLight_OnSample(NightLight *nl, uint16_t ch0, uint16_t ch1);
void NightLight_OnSensorError(NightLight *nl);
void NightLight_Tick(NightLight *nl, uint32_t now100ms, bool pir_level);
void NightLight_ComputeTarget(NightLight *nl, uint32_t now100ms);
void NightLight_FadeStep(NightLight *nl);
uint32_t NightLight_HoldRemaining(const NightLight *nl, uint32_t now100ms);
uint32_t NightLight_WarmupRemaining(const NightLight *nl, uint32_t now100ms);
#endif
