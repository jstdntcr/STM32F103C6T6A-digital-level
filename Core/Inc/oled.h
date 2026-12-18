#ifndef OLED_H
#define OLED_H

#include <stdbool.h>
#include <stdint.h>

#define OLED_ADDRESS 0x3Cu
#define OLED_WIDTH   128u
#define OLED_HEIGHT   64u

bool oled_init(void);
void oled_clear(void);
void oled_draw_text(uint16_t x, uint16_t y, const char *text, uint8_t scale);
bool oled_update(void);

#endif
