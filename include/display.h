#ifndef TREASURE_QUEST_DISPLAY_H
#define TREASURE_QUEST_DISPLAY_H
#include <stdbool.h>
#include <stdint.h>
void display_init(void);
void display_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1);
void display_write_pixels(const uint16_t *pixels, uint32_t count);
void display_dma_send_frame(const uint16_t *pixels);
void display_dma_send_diff(const uint16_t *pixels, uint16_t *previous_pixels, bool force_full);
void display_set_backlight(bool enabled);
void display_wake(void);
#endif
