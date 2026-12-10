#ifndef TREASURE_QUEST_AUDIO_H
#define TREASURE_QUEST_AUDIO_H
#include <stdint.h>
void buzzer_init(void);
void buzzer_tone(uint32_t frequency_hz, uint16_t duration_ms);
void buzzer_stop(void);
void buzzer_update(uint32_t now_ms);
#endif
