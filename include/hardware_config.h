#ifndef TREASURE_QUEST_HARDWARE_CONFIG_H
#define TREASURE_QUEST_HARDWARE_CONFIG_H

/* Change these in one place to match a different console/display carrier. */
#define DISPLAY_SPI_INSTANCE spi0
/* Raise/lower to match the panel and wiring; many ILI9341 modules tolerate 40 MHz. */
#define DISPLAY_SPI_BAUD_HZ 40000000u
#define DISPLAY_WIDTH 240
#define DISPLAY_HEIGHT 320
#define DISPLAY_ROTATION 0 /* Portrait */

#define PIN_DISPLAY_SCK 18
#define PIN_DISPLAY_MOSI 19
#define PIN_DISPLAY_MISO 16
#define PIN_DISPLAY_CS 17
#define PIN_DISPLAY_DC 20
#define PIN_DISPLAY_RESET 21
#define PIN_DISPLAY_BACKLIGHT 22

#define PIN_BUTTON_UP 2
#define PIN_BUTTON_DOWN 3
#define PIN_BUTTON_LEFT 4
#define PIN_BUTTON_RIGHT 5
#define PIN_BUTTON_ACTION 6
#define PIN_BUTTON_MENU 7
#define BUTTON_DEBOUNCE_MS 25u
#define BUTTON_REPEAT_DELAY_MS 350u
#define BUTTON_REPEAT_RATE_MS 120u

#define PIN_BUZZER 15
#define BUZZER_PWM_SLICE 7

#define TILE_SIZE 16
#define MAP_COLUMNS 14
#define MAP_ROWS 18
#define HUD_HEIGHT 32
#define GAME_FPS 60
#define GAME_FRAME_US (1000000u / GAME_FPS)

/* Reserve the final 4 KiB sector of the configured flash device for scores. */
#ifndef SCORE_FLASH_BYTES
#define SCORE_FLASH_BYTES 2097152u
#endif
#define SCORE_FLASH_OFFSET (SCORE_FLASH_BYTES - 4096u)
#endif
