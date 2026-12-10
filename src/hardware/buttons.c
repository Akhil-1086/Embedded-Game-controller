#include "input.h"
#include "hardware_config.h"
#include "hardware/gpio.h"
#include "pico/stdlib.h"

static const uint8_t pins[BUTTON_COUNT] = {
    PIN_BUTTON_UP, PIN_BUTTON_DOWN, PIN_BUTTON_LEFT,
    PIN_BUTTON_RIGHT, PIN_BUTTON_ACTION, PIN_BUTTON_MENU
};
static bool stable[BUTTON_COUNT], candidate[BUTTON_COUNT];
static uint32_t candidate_since[BUTTON_COUNT], next_repeat[BUTTON_COUNT];
static button_state_t state;

void buttons_init(void) {
    for (unsigned i = 0; i < BUTTON_COUNT; ++i) {
        gpio_init(pins[i]); gpio_set_dir(pins[i], GPIO_IN); gpio_pull_up(pins[i]);
        stable[i] = candidate[i] = false; candidate_since[i] = to_ms_since_boot(get_absolute_time());
        next_repeat[i] = 0;
    }
    state = (button_state_t){0};
}
void buttons_update(uint32_t now_ms) {
    state.pressed = state.released = state.repeated = 0;
    for (unsigned i = 0; i < BUTTON_COUNT; ++i) {
        bool raw = !gpio_get(pins[i]);
        uint32_t bit = 1u << i;
        if (raw != candidate[i]) { candidate[i] = raw; candidate_since[i] = now_ms; }
        if (candidate[i] != stable[i] && (uint32_t)(now_ms - candidate_since[i]) >= BUTTON_DEBOUNCE_MS) {
            stable[i] = candidate[i];
            if (stable[i]) { state.pressed |= bit; next_repeat[i] = now_ms + BUTTON_REPEAT_DELAY_MS; }
            else state.released |= bit;
        }
        if (stable[i]) {
            state.held |= bit;
            if ((int32_t)(now_ms - next_repeat[i]) >= 0) {
                state.repeated |= bit; next_repeat[i] = now_ms + BUTTON_REPEAT_RATE_MS;
            }
        } else state.held &= ~bit;
    }
}
button_state_t buttons_get_state(void) { return state; }
bool buttons_is_held(button_id_t button) { return (state.held & (1u << button)) != 0; }
bool buttons_was_pressed(button_id_t button) { return (state.pressed & (1u << button)) != 0; }
