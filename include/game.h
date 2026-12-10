#ifndef TREASURE_QUEST_GAME_H
#define TREASURE_QUEST_GAME_H
#include <stdbool.h>
#include <stdint.h>
#include "arcade_games.h"
#include "hardware_config.h"
#include "input.h"

typedef enum {
    SCREEN_PICKER, SCREEN_GAME_MENU, SCREEN_PLAY, SCREEN_PAUSE, SCREEN_LEVEL_DONE,
    SCREEN_GAME_OVER, SCREEN_VICTORY, SCREEN_SCORES, SCREEN_SETTINGS,
    SCREEN_SNAKE_SELECT, SCREEN_SNAKE, SCREEN_BOUNCE
} game_screen_t;
typedef enum { TILE_FLOOR, TILE_WALL, TILE_DIAMOND, TILE_COIN, TILE_KEY, TILE_DOOR, TILE_TRAP, TILE_EXIT } tile_t;
typedef enum { SFX_NONE, SFX_DIAMOND, SFX_COIN, SFX_COLLECT, SFX_DOOR, SFX_DAMAGE, SFX_ENEMY, SFX_LEVEL, SFX_GAME_OVER } sound_event_t;
typedef struct {
    game_screen_t screen;
    uint8_t level, lives, diamonds, menu_selection;
    uint16_t score, high_score;
    uint8_t player_x, player_y, enemy_x, enemy_y, map[MAP_ROWS][MAP_COLUMNS];
    uint8_t enemy_target_x, enemy_target_y;
    uint8_t player_facing, player_walk_frame;
    uint8_t keys;
    uint32_t last_move_ms, last_enemy_ms, last_damage_ms, enemy_last_seen_ms;
    uint32_t frame_count;
    snake_state_t snake;
    bounce_state_t bounce;
    uint8_t snake_selected_level;
    uint8_t game_menu_game;
    game_screen_t menu_return_screen;
    bool debug_overlay, sound_enabled, continue_available, enemy_alerted;
    bool snake_started, bounce_started;
    bool sleep_requested;
    bool damage_recent;
    sound_event_t sound_event;
} game_state_t;

void game_init(game_state_t *game, uint16_t treasure_best, uint16_t snake_best, uint16_t bounce_best);
void game_update(game_state_t *game, const button_state_t *buttons, uint32_t now_ms);
void game_render(const game_state_t *game);
uint16_t game_current_high_score(const game_state_t *game);

#endif
