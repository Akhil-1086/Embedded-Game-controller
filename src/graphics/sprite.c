#include "sprites.h"
#include "framebuffer.h"
#include "game_art.h"

static const uint16_t *const player_frames[4][2] = {
    { sprite_data_player_up_0,    sprite_data_player_up_1 },
    { sprite_data_player_down_0,  sprite_data_player_down_1 },
    { sprite_data_player_left_0,  sprite_data_player_left_1 },
    { sprite_data_player_right_0, sprite_data_player_right_1 }
};

static void draw_16x16(int16_t x, int16_t y, const uint16_t *pixels) {
    if (!pixels) return;
    for (int16_t row = 0; row < 16; ++row) {
        for (int16_t col = 0; col < 16; ++col) {
            uint16_t color = pixels[row * 16 + col];
            if (color != GAME_ART_TRANSPARENT) gfx_pixel(x + col, y + row, color);
        }
    }
}

void sprite_draw_player(int16_t x, int16_t y, uint8_t facing, uint8_t walk_frame) {
    if (facing > PLAYER_FACE_RIGHT) facing = PLAYER_FACE_DOWN;
    draw_16x16(x, y, player_frames[facing][walk_frame & 1u]);
}

void sprite_draw_enemy(int16_t x, int16_t y, uint8_t frame) {
    draw_16x16(x, y, (frame & 1u) ? sprite_data_enemy_1 : sprite_data_enemy_0);
}
