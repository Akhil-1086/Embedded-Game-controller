#include "audio.h"
#include "display.h"
#include "framebuffer.h"
#include "game.h"
#include "hardware_config.h"
#include "input.h"
#include "performance.h"
#include "power_manager.h"
#include "storage.h"
#include "video_worker.h"
#include "pico/stdlib.h"

static void play_event(game_state_t *game) {
    if(!game->sound_enabled){buzzer_stop();return;}
    switch(game->sound_event) {
        case SFX_DIAMOND:buzzer_tone(1320,22);break;
        case SFX_COLLECT:buzzer_tone(1480,22);break;
        case SFX_DOOR:buzzer_tone(440,130);break;
        case SFX_DAMAGE:buzzer_tone(180,180);break;
        case SFX_ENEMY:buzzer_tone(260,100);break;
        case SFX_LEVEL:buzzer_tone(1500,220);break;
        case SFX_GAME_OVER:buzzer_tone(120,400);break;
        default:break;
    }
}

static void poll_and_run_fixed_steps(game_state_t *game,uint64_t *next_update_us,button_state_t *pending) {
    uint32_t now_ms=to_ms_since_boot(get_absolute_time());
    buttons_update(now_ms);
    button_state_t observed=buttons_get_state();
    pending->held=observed.held;
    pending->pressed|=observed.pressed;
    pending->released|=observed.released;
    pending->repeated|=observed.repeated;
    uint64_t now_us=time_us_64();
    while(now_us>=*next_update_us) {
        performance_game_begin();
        game_update(game,pending,now_ms);
        performance_game_end();
        pending->pressed=pending->released=pending->repeated=0;
        play_event(game);
        *next_update_us+=GAME_FRAME_US;
        if(now_us>*next_update_us+100000u)*next_update_us=now_us+GAME_FRAME_US;
    }
}

int main(void) {
    stdio_init_all();
    display_init();
    gfx_init();
    buttons_init();
    buzzer_init();
    video_worker_init();
    storage_init();
    performance_init();

    game_state_t game;
    game_init(&game,
              storage_load_game_high_score(STORAGE_SCORE_TREASURE),
              storage_load_game_high_score(STORAGE_SCORE_SNAKE),
              storage_load_game_high_score(STORAGE_SCORE_BOUNCE));
    uint64_t next_update_us=time_us_64();
    button_state_t pending_input={0};
    for(;;) {
        /* Never draw into the one framebuffer until Core 1's DMA has finished reading it. */
        video_worker_wait();
        if(game.sleep_requested){game.sleep_requested=false;power_sleep_until_button();buttons_init();buzzer_init();video_worker_invalidate();}
        uint64_t frame_start_us=time_us_64();
        absolute_time_t frame_start_time=get_absolute_time();
        poll_and_run_fixed_steps(&game,&next_update_us,&pending_input);

        performance_render_begin();
        game_render(&game);
        performance_render_end();
        gfx_present();

        /* Core 0 continues fixed-rate simulation/input while Core 1 transfers the prior frame. */
        while(time_us_64()-frame_start_us<GAME_FRAME_US) {
            uint32_t now=to_ms_since_boot(get_absolute_time());
            poll_and_run_fixed_steps(&game,&next_update_us,&pending_input);
            buzzer_update(now);
            sleep_us(250);
        }
        video_worker_wait();
        performance_frame_end((uint32_t)absolute_time_diff_us(frame_start_time,get_absolute_time()));
    }
}
