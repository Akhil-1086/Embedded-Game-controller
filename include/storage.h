#ifndef TREASURE_QUEST_STORAGE_H
#define TREASURE_QUEST_STORAGE_H
#include <stdint.h>

typedef enum {
    STORAGE_SCORE_TREASURE = 0,
    STORAGE_SCORE_SNAKE = 1,
    STORAGE_SCORE_BOUNCE = 2,
    STORAGE_SCORE_COUNT = 3
} storage_score_game_t;

void storage_init(void);
uint16_t storage_load_high_score(void);
void storage_save_high_score(uint16_t score);
uint16_t storage_load_game_high_score(storage_score_game_t game);
void storage_save_game_high_score(storage_score_game_t game,uint16_t score);
#endif
