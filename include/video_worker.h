#ifndef TREASURE_QUEST_VIDEO_WORKER_H
#define TREASURE_QUEST_VIDEO_WORKER_H
#include <stdbool.h>
#include <stdint.h>
void video_worker_init(void);
void video_worker_invalidate(void);
void video_worker_submit(const uint16_t *framebuffer);
void video_worker_wait(void);
bool video_worker_busy(void);
#endif
