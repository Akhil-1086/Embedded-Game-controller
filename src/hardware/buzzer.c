#include "audio.h"
#include "hardware_config.h"
#include "hardware/gpio.h"
#include "hardware/clocks.h"
#include "hardware/pwm.h"
#include "pico/stdlib.h"

static absolute_time_t stop_at;
static bool sounding;
void buzzer_init(void) {
    gpio_set_function(PIN_BUZZER, GPIO_FUNC_PWM);
    pwm_set_enabled(BUZZER_PWM_SLICE, false);
    pwm_set_gpio_level(PIN_BUZZER, 0);
}
void buzzer_tone(uint32_t frequency_hz, uint16_t duration_ms) {
    if (frequency_hz == 0) { buzzer_stop(); return; }
    uint32_t clock = clock_get_hz(clk_sys);
    float divider = (float)clock / ((float)frequency_hz * 65536.0f);
    if (divider < 1.0f) divider = 1.0f;
    if (divider > 255.0f) divider = 255.0f;
    pwm_set_clkdiv(BUZZER_PWM_SLICE, divider);
    uint32_t top = (uint32_t)((float)clock / (divider * (float)frequency_hz));
    if (top < 2) top = 2;
    if (top > 65536) top = 65536;
    pwm_set_wrap(BUZZER_PWM_SLICE, (uint16_t)(top - 1));
    pwm_set_gpio_level(PIN_BUZZER, (uint16_t)(top / 2));
    pwm_set_enabled(BUZZER_PWM_SLICE, true);
    stop_at = make_timeout_time_ms(duration_ms);
    sounding = duration_ms != 0;
    if (!sounding) buzzer_stop();
}
void buzzer_stop(void) {
    pwm_set_enabled(BUZZER_PWM_SLICE, false);
    pwm_set_gpio_level(PIN_BUZZER, 0);
    sounding = false;
}
void buzzer_update(uint32_t now_ms) {
    (void)now_ms;
    if (sounding && time_reached(stop_at)) buzzer_stop();
}
