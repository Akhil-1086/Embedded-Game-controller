#include "power_manager.h"
#include "audio.h"
#include "display.h"
#include "hardware_config.h"
#include "hardware/gpio.h"
#include "pico/low_power.h"
#include "pico/stdlib.h"
void power_sleep_until_button(void) {
    buzzer_stop();
    display_set_backlight(false);
    /* Require release first, then use ACTION's falling edge to wake from dormant. */
    while(!gpio_get(PIN_BUTTON_ACTION)) sleep_ms(10);
    low_power_set_pins_low_leakage_exclude_mask(1u << PIN_BUTTON_ACTION);
    int result=low_power_dormant_until_gpio_pin_state(PIN_BUTTON_ACTION,true,false,DORMANT_CLOCK_SOURCE_ROSC,NULL);
    display_wake();
    if(result==0)sleep_ms(30);
}
