#ifndef TREASURE_QUEST_INPUT_H
#define TREASURE_QUEST_INPUT_H
#include <stdbool.h>
#include <stdint.h>
typedef enum {
    BUTTON_UP = 0, BUTTON_DOWN, BUTTON_LEFT, BUTTON_RIGHT,
    BUTTON_ACTION, BUTTON_MENU, BUTTON_COUNT
} button_id_t;
typedef struct {
    uint32_t held;
    uint32_t pressed;
    uint32_t released;
    uint32_t repeated;
} button_state_t;
void buttons_init(void);
void buttons_update(uint32_t now_ms);
button_state_t buttons_get_state(void);
bool buttons_is_held(button_id_t button);
bool buttons_was_pressed(button_id_t button);
#endif
