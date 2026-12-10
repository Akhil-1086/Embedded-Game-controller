#ifndef TREASURE_QUEST_PERFORMANCE_H
#define TREASURE_QUEST_PERFORMANCE_H
#include <stdint.h>
#define PERFORMANCE_HISTORY_LENGTH 200u
typedef struct {
    uint32_t render_us, dma_us, game_us, frame_us, average_frame_us, max_frame_us;
    uint32_t display_pixels, frames, fps;
} performance_stats_t;
void performance_init(void);
void performance_render_begin(void);
void performance_render_end(void);
void performance_dma_begin(void);
void performance_dma_end(void);
void performance_game_begin(void);
void performance_game_end(void);
void performance_frame_end(uint32_t elapsed_us);
performance_stats_t performance_get(void);
uint32_t performance_fps(void);
uint32_t performance_history_value(uint32_t index);
uint32_t performance_history_cursor(void);
void performance_set_display_pixels(uint32_t pixels);
#endif
