#include "performance.h"
#include "pico/stdlib.h"
static performance_stats_t stats;
static absolute_time_t render_mark, dma_mark, game_mark;
static uint32_t frame_times[8], current_fps;
static uint8_t frame_time_cursor, frame_time_count;
static uint8_t fps_history[PERFORMANCE_HISTORY_LENGTH];
static uint32_t history_cursor;
static uint64_t history_sample_at;

void performance_init(void) {
    stats = (performance_stats_t){0};
    for (uint32_t i=0;i<8;++i) frame_times[i]=0;
    for (uint32_t i=0;i<PERFORMANCE_HISTORY_LENGTH;++i) fps_history[i]=0;
    frame_time_cursor=frame_time_count=0;
    history_cursor=0;
    current_fps=0;
    history_sample_at=time_us_64();
}
void performance_render_begin(void) { render_mark = get_absolute_time(); }
void performance_render_end(void) { stats.render_us = absolute_time_diff_us(render_mark, get_absolute_time()); }
void performance_dma_begin(void) { dma_mark = get_absolute_time(); }
void performance_dma_end(void) { __atomic_store_n(&stats.dma_us,(uint32_t)absolute_time_diff_us(dma_mark, get_absolute_time()),__ATOMIC_RELEASE); }
void performance_game_begin(void) { game_mark = get_absolute_time(); }
void performance_game_end(void) { stats.game_us = absolute_time_diff_us(game_mark, get_absolute_time()); }
void performance_frame_end(uint32_t elapsed_us) {
    stats.dma_us=__atomic_load_n(&stats.dma_us,__ATOMIC_ACQUIRE);
    stats.frame_us = elapsed_us;
    stats.average_frame_us = (uint32_t)((int64_t)stats.average_frame_us + ((int64_t)elapsed_us - stats.average_frame_us)/(stats.frames+1u));
    if (stats.frame_us > stats.max_frame_us) stats.max_frame_us = stats.frame_us;
    ++stats.frames;
    frame_times[frame_time_cursor]=elapsed_us;
    frame_time_cursor=(uint8_t)((frame_time_cursor+1u)%8u);
    if(frame_time_count<8u)++frame_time_count;
    uint64_t recent_sum=0;
    for(uint8_t i=0;i<frame_time_count;++i)recent_sum+=frame_times[i];
    current_fps=recent_sum?(uint32_t)(((uint64_t)frame_time_count*1000000u)/recent_sum):0;
    uint64_t now = time_us_64();
    if(now-history_sample_at>=100000u) {
        fps_history[history_cursor]=(uint8_t)(current_fps>255u?255u:current_fps);
        history_cursor=(history_cursor+1u)%PERFORMANCE_HISTORY_LENGTH;
        history_sample_at=now;
    }
}
performance_stats_t performance_get(void) {
    return (performance_stats_t){
        .render_us=stats.render_us,
        .dma_us=__atomic_load_n(&stats.dma_us,__ATOMIC_ACQUIRE),
        .game_us=stats.game_us,
        .frame_us=stats.frame_us,
        .average_frame_us=stats.average_frame_us,
        .max_frame_us=stats.max_frame_us,
        .display_pixels=__atomic_load_n(&stats.display_pixels,__ATOMIC_ACQUIRE),
        .frames=stats.frames,
        .fps=current_fps
    };
}
uint32_t performance_fps(void) { return current_fps; }
uint32_t performance_history_value(uint32_t index) {
    return index<PERFORMANCE_HISTORY_LENGTH?fps_history[index]:0;
}
uint32_t performance_history_cursor(void) { return history_cursor; }
void performance_set_display_pixels(uint32_t pixels) {
    __atomic_store_n(&stats.display_pixels,pixels,__ATOMIC_RELEASE);
}
