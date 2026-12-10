#ifndef TREASURE_QUEST_SPRITES_H
#define TREASURE_QUEST_SPRITES_H
#include <stdint.h>
#define GAME_ART_TRANSPARENT 0x0123u
enum { PLAYER_FACE_UP, PLAYER_FACE_DOWN, PLAYER_FACE_LEFT, PLAYER_FACE_RIGHT };
void sprite_draw_player(int16_t x, int16_t y, uint8_t facing, uint8_t walk_frame);
void sprite_draw_enemy(int16_t x, int16_t y, uint8_t frame);
#endif
