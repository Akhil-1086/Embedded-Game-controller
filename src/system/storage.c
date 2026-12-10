#include "storage.h"
#include "hardware_config.h"
#include "hardware/flash.h"
#include "pico/flash.h"
#include "pico/multicore.h"
#include "pico/platform.h"
#include "pico/error.h"
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <stdint.h>

#define SCORE_MAGIC_V1 0x54515343u
#define SCORE_MAGIC_V2 0x54515344u
typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint16_t score;
    uint16_t inverse;
    uint32_t crc;
    uint8_t reserved[244];
} score_record_v1_t;
typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint16_t scores[STORAGE_SCORE_COUNT];
    uint16_t inverse[STORAGE_SCORE_COUNT];
    uint32_t crc;
    uint8_t reserved[236];
} score_record_v2_t;
_Static_assert(sizeof(score_record_v1_t)==FLASH_PAGE_SIZE,"legacy score record must fill one flash page");
_Static_assert(sizeof(score_record_v2_t)==FLASH_PAGE_SIZE,"score record must fill one flash page");
static uint16_t cached_scores[STORAGE_SCORE_COUNT];
static bool scores_loaded;
extern uint8_t __flash_binary_end;
static uint32_t crc32(const uint8_t *data,size_t length) {
    uint32_t crc=0xffffffffu;
    for(size_t i=0;i<length;++i){crc^=data[i];for(unsigned b=0;b<8;++b)crc=(crc>>1)^((0u-(crc&1u))&0xedb88320u);}
    return ~crc;
}
static const uint8_t *flash_record(void){return (const uint8_t *)(XIP_BASE+SCORE_FLASH_OFFSET);}
static void load_scores(void) {
    memset(cached_scores,0,sizeof(cached_scores));
    uint32_t magic;
    memcpy(&magic,flash_record(),sizeof(magic));
    if(magic==SCORE_MAGIC_V1) {
        score_record_v1_t old_record;
        memcpy(&old_record,flash_record(),sizeof(old_record));
        if((uint16_t)~old_record.score==old_record.inverse&&
           crc32((const uint8_t*)&old_record,8)==old_record.crc)
            cached_scores[STORAGE_SCORE_TREASURE]=old_record.score;
    } else if(magic==SCORE_MAGIC_V2) {
        score_record_v2_t record;
        memcpy(&record,flash_record(),sizeof(record));
        bool valid=crc32((const uint8_t*)&record,offsetof(score_record_v2_t,crc))==record.crc;
        for(unsigned i=0;i<STORAGE_SCORE_COUNT;++i)
            if((uint16_t)~record.scores[i]!=record.inverse[i])valid=false;
        if(valid)memcpy(cached_scores,record.scores,sizeof(cached_scores));
    }
    scores_loaded=true;
}

void storage_init(void) {
    scores_loaded=false;
    load_scores();
}

uint16_t storage_load_game_high_score(storage_score_game_t game) {
    if(!scores_loaded)load_scores();
    if(game>=STORAGE_SCORE_COUNT)return 0;
    return cached_scores[game];
}

uint16_t storage_load_high_score(void) {
    return storage_load_game_high_score(STORAGE_SCORE_TREASURE);
}
typedef struct { uint8_t page[FLASH_PAGE_SIZE]; } __attribute__((aligned(4))) write_args_t;
static void write_record(void *context) {
    write_args_t *args=(write_args_t*)context;
    flash_range_erase(SCORE_FLASH_OFFSET,FLASH_SECTOR_SIZE);
    flash_range_program(SCORE_FLASH_OFFSET,args->page,FLASH_PAGE_SIZE);
}
void storage_save_game_high_score(storage_score_game_t game,uint16_t score) {
    if(game>=STORAGE_SCORE_COUNT)return;
    if(!scores_loaded)load_scores();
    if(score<=cached_scores[game])return;
    /* Refuse to erase the score sector if the linked image reaches into it. */
    if((uintptr_t)&__flash_binary_end >= (uintptr_t)(XIP_BASE+SCORE_FLASH_OFFSET))return;
    score_record_v2_t record;
    memset(&record,0xff,sizeof(record));
    record.magic=SCORE_MAGIC_V2;
    memcpy(record.scores,cached_scores,sizeof(cached_scores));
    record.scores[game]=score;
    for(unsigned i=0;i<STORAGE_SCORE_COUNT;++i)record.inverse[i]=(uint16_t)~record.scores[i];
    record.crc=crc32((const uint8_t*)&record,offsetof(score_record_v2_t,crc));
    write_args_t args;memset(args.page,0xff,sizeof(args.page));memcpy(args.page,&record,sizeof(record));
    if(flash_safe_execute(write_record,&args,1000)==PICO_OK)cached_scores[game]=score;
}

void storage_save_high_score(uint16_t score) {
    storage_save_game_high_score(STORAGE_SCORE_TREASURE,score);
}
