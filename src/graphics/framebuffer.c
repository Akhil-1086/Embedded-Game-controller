#include "framebuffer.h"
#include "display.h"
#include "video_worker.h"

static uint16_t framebuffer[DISPLAY_WIDTH * DISPLAY_HEIGHT];
void gfx_init(void) { }
uint16_t *gfx_framebuffer(void) { return framebuffer; }
void gfx_clear(uint16_t color) {
    for (unsigned i = 0; i < DISPLAY_WIDTH * DISPLAY_HEIGHT; ++i) framebuffer[i] = color;
}
void gfx_pixel(int16_t x, int16_t y, uint16_t color) {
    if (x < 0 || y < 0 || x >= DISPLAY_WIDTH || y >= DISPLAY_HEIGHT) return;
    framebuffer[(uint32_t)y * DISPLAY_WIDTH + (uint16_t)x] = color;
}
void gfx_fill_rect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
    if (w <= 0 || h <= 0) return;
    int32_t x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y;
    int32_t x1 = (int32_t)x + w, y1 = (int32_t)y + h;
    if (x1 > DISPLAY_WIDTH) x1 = DISPLAY_WIDTH;
    if (y1 > DISPLAY_HEIGHT) y1 = DISPLAY_HEIGHT;
    if (x0 >= x1 || y0 >= y1) return;
    for (int32_t row = y0; row < y1; ++row) {
        uint16_t *destination = &framebuffer[(uint32_t)row * DISPLAY_WIDTH + (uint32_t)x0];
        for (int32_t col = x0; col < x1; ++col) destination[col - x0] = color;
    }
}
void gfx_present(void) { video_worker_submit(framebuffer); }
