#ifndef ORZO_DISPLAY_5641AS_H
#define ORZO_DISPLAY_5641AS_H
#include "alarm_logic.h"
#include <stdint.h>
void display_init(void);
void display_show_state(const AlarmLogic *a, uint32_t now_ms);
/* TIM6 megszakitasbol, 1 ms idokozonként */
void display_mux_tick(void);
#endif
