#include "video_worker.h"
#include "display.h"
#include "hardware_config.h"
#include "pico/multicore.h"
#include "pico/util/queue.h"
#include "hardware/sync.h"

static queue_t frame_queue;
static volatile bool busy;
static bool initialized;
static uint16_t previous_frame[DISPLAY_WIDTH * DISPLAY_HEIGHT];
static volatile bool first_frame=true;
static void display_core(void) {
    multicore_lockout_victim_init();
    for (;;) {
        const uint16_t *pixels;
        queue_remove_blocking(&frame_queue,&pixels);
        bool force_full=__atomic_load_n(&first_frame,__ATOMIC_ACQUIRE);
        display_dma_send_diff(pixels,previous_frame,force_full);
        if(force_full)__atomic_store_n(&first_frame,false,__ATOMIC_RELEASE);
        __atomic_store_n(&busy,false,__ATOMIC_RELEASE);
        __sev();
    }
}
void video_worker_init(void) {
    if(initialized)return;
    queue_init(&frame_queue,sizeof(const uint16_t *),1);
    multicore_launch_core1(display_core);
    initialized=true;
}
void video_worker_invalidate(void) {
    video_worker_wait();
    __atomic_store_n(&first_frame,true,__ATOMIC_RELEASE);
}
void video_worker_submit(const uint16_t *framebuffer) {
    video_worker_wait();
    __dmb();
    __atomic_store_n(&busy,true,__ATOMIC_RELEASE);
    queue_add_blocking(&frame_queue,&framebuffer);
}
void video_worker_wait(void) {
    while(__atomic_load_n(&busy,__ATOMIC_ACQUIRE)) __wfe();
}
bool video_worker_busy(void) { return __atomic_load_n(&busy,__ATOMIC_ACQUIRE); }
