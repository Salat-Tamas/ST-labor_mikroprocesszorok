#ifndef RC522_H
#define RC522_H
#include <stdbool.h>
#include <stdint.h>
bool rc522_init(void);
bool rc522_uid(uint8_t *uid, uint8_t *len); /* 4, 7 or 10 byte UID */
#endif
