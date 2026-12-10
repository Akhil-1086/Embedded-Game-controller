#ifndef TREASURE_QUEST_ARCADE_GAMES_H
#define TREASURE_QUEST_ARCADE_GAMES_H

#include <stdbool.h>
#include <stdint.h>
#include "input.h"

#define SNAKE_CAPACITY 480u
#define SNAKE_MAX_OBSTACLES 24u
#define BOUNCE_MAP_WIDTH 15u
#define BOUNCE_MAP_HEIGHT 18u
#define BOUNCE_MAP_CELLS (BOUNCE_MAP_WIDTH*BOUNCE_MAP_HEIGHT)
#define BOUNCE_LEVEL_COUNT 3u

typedef struct {
    uint16_t cells[SNAKE_CAPACITY];
    uint16_t tail, length, food, score, best_score;
    uint32_t last_move_ms, random_state, bonus_expire_ms;
    uint16_t bonus_food;
    uint8_t direction, level, obstacle_count, foods_eaten;
    uint16_t obstacles[SNAKE_MAX_OBSTACLES];
    bool dead, won;
} snake_state_t;

typedef struct {
    int16_t x, y, velocity_x, velocity_y;
    uint16_t score, best_score;
    uint16_t checkpoint_x, checkpoint_y;
    uint8_t lives, level, rings_remaining, invulnerability, jump_buffer;
    char tiles[BOUNCE_MAP_CELLS];
    bool large, grounded, game_over, won;
} bounce_state_t;

void snake_start(snake_state_t *state, uint32_t seed, uint8_t level);
void snake_update(snake_state_t *state, const button_state_t *buttons, uint32_t now_ms);
void snake_render(const snake_state_t *state, uint32_t fps);
void bounce_start(bounce_state_t *state);
void bounce_update(bounce_state_t *state, const button_state_t *buttons);
void bounce_render(const bounce_state_t *state, uint32_t fps);

#endif
