#ifndef TREASURE_QUEST_FRAMEBUFFER_H
#define TREASURE_QUEST_FRAMEBUFFER_H
#include <stdint.h>
#include "hardware_config.h"

#define RGB565(r,g,b) ((uint16_t)((((uint16_t)(r) & 0xF8u) << 8) | (((uint16_t)(g) & 0xFCu) << 3) | ((uint16_t)(b) >> 3)))

void gfx_init(void);
void gfx_clear(uint16_t color);
void gfx_pixel(int16_t x, int16_t y, uint16_t color);
void gfx_fill_rect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
void gfx_present(void);
uint16_t *gfx_framebuffer(void);
void gfx_text(int16_t x, int16_t y, const char *text, uint16_t foreground, uint16_t background, uint8_t scale);
void gfx_sprite(int16_t x, int16_t y, const uint8_t *rows, uint8_t width, uint8_t height, uint16_t color);

#endif
