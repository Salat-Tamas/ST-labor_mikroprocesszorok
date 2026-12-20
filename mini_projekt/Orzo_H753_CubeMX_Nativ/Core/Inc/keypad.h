#ifndef KEYPAD_H
#define KEYPAD_H
#include <stdint.h>
char keypad_poll(uint32_t now_ms); /* returns a new character once, or 0 */
#endif
