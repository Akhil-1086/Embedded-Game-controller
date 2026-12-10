#include "arcade_games.h"
#include "framebuffer.h"
#include "hardware_config.h"
#include <stdio.h>

#define SNAKE_COLUMNS 20u
#define SNAKE_ROWS 24u
#define SNAKE_CELL 12u
#define NO_BONUS_FOOD UINT16_MAX
#define C_BG RGB565(10,15,28)
#define C_BOARD RGB565(15,28,38)
#define C_GRID RGB565(28,47,58)
#define C_GREEN RGB565(53,219,132)
#define C_HEAD RGB565(125,255,177)
#define C_RED RGB565(246,83,78)
#define C_GOLD RGB565(255,196,55)
#define C_WHITE RGB565(238,242,252)
#define C_MUTED RGB565(134,150,177)
#define C_OBSTACLE RGB565(111,113,164)

static const uint16_t level_two_obstacles[] = {
    6u*SNAKE_COLUMNS+5u, 7u*SNAKE_COLUMNS+5u, 8u*SNAKE_COLUMNS+5u,
    9u*SNAKE_COLUMNS+5u, 10u*SNAKE_COLUMNS+5u,
    13u*SNAKE_COLUMNS+14u, 14u*SNAKE_COLUMNS+14u, 15u*SNAKE_COLUMNS+14u,
    16u*SNAKE_COLUMNS+14u, 17u*SNAKE_COLUMNS+14u
};

static const uint16_t level_three_obstacles[] = {
    4u*SNAKE_COLUMNS+8u, 4u*SNAKE_COLUMNS+9u, 4u*SNAKE_COLUMNS+10u,
    4u*SNAKE_COLUMNS+11u, 4u*SNAKE_COLUMNS+12u,
    19u*SNAKE_COLUMNS+7u, 19u*SNAKE_COLUMNS+8u, 19u*SNAKE_COLUMNS+9u,
    19u*SNAKE_COLUMNS+10u, 19u*SNAKE_COLUMNS+11u, 19u*SNAKE_COLUMNS+12u
};

static uint32_t random_next(snake_state_t *s) {
    uint32_t x=s->random_state;
    if(!x)x=0x6d2b79f5u;
    x^=x<<13;x^=x>>17;x^=x<<5;
    s->random_state=x;
    return x;
}

static bool occupied(const snake_state_t *s,uint16_t cell) {
    for(uint16_t i=0;i<s->length;++i)
        if(s->cells[(s->tail+i)%SNAKE_CAPACITY]==cell)return true;
    return false;
}

static bool obstacle_at(const snake_state_t *s,uint16_t cell) {
    for(uint8_t i=0;i<s->obstacle_count;++i)
        if(s->obstacles[i]==cell)return true;
    return false;
}

static void add_obstacle_set(snake_state_t *s,const uint16_t *cells,size_t count) {
    for(size_t i=0;i<count&&s->obstacle_count<SNAKE_MAX_OBSTACLES;++i) {
        uint16_t cell=cells[i];
        if(!occupied(s,cell)&&!obstacle_at(s,cell))
            s->obstacles[s->obstacle_count++]=cell;
    }
}

static void add_level_obstacles(snake_state_t *s,uint8_t level) {
    if(level>=1u)
        add_obstacle_set(s,level_two_obstacles,sizeof(level_two_obstacles)/sizeof(level_two_obstacles[0]));
    if(level>=2u)
        add_obstacle_set(s,level_three_obstacles,sizeof(level_three_obstacles)/sizeof(level_three_obstacles[0]));
}

static void place_food(snake_state_t *s) {
    if((uint32_t)s->length+s->obstacle_count>=SNAKE_CAPACITY){s->dead=true;s->won=true;return;}
    uint16_t cell;
    do { cell=(uint16_t)(random_next(s)%SNAKE_CAPACITY); }
    while(occupied(s,cell)||obstacle_at(s,cell));
    s->food=cell;
}

static void place_bonus_food(snake_state_t *s,uint32_t now) {
    uint16_t cell;
    do { cell=(uint16_t)(random_next(s)%SNAKE_CAPACITY); }
    while(cell==s->food||occupied(s,cell)||obstacle_at(s,cell));
    s->bonus_food=cell;
    s->bonus_expire_ms=now+7000u;
}

void snake_start(snake_state_t *s,uint32_t seed,uint8_t level) {
    uint16_t best_score=s->best_score;
    *s=(snake_state_t){0};
    s->best_score=best_score;
    if(level>2u)level=2u;
    s->level=level;
    s->bonus_food=NO_BONUS_FOOD;
    s->random_state=seed^0x9e3779b9u;
    s->tail=0;s->length=4;s->direction=1;
    for(uint16_t i=0;i<s->length;++i)
        s->cells[i]=(uint16_t)(12u*SNAKE_COLUMNS+8u+i);
    s->last_move_ms=seed;
    add_level_obstacles(s,s->level);
    place_food(s);
}

void snake_update(snake_state_t *s,const button_state_t *b,uint32_t now) {
    if(s->dead) {
        if(b->pressed&(1u<<BUTTON_ACTION))snake_start(s,now+0x31415927u,s->level);
        return;
    }
    if(s->bonus_food!=NO_BONUS_FOOD&&(int32_t)(now-s->bonus_expire_ms)>=0)
        s->bonus_food=NO_BONUS_FOOD;
    uint32_t turn=b->pressed|b->repeated;
    if((turn&(1u<<BUTTON_UP))&&s->direction!=2)s->direction=0;
    else if((turn&(1u<<BUTTON_RIGHT))&&s->direction!=3)s->direction=1;
    else if((turn&(1u<<BUTTON_DOWN))&&s->direction!=0)s->direction=2;
    else if((turn&(1u<<BUTTON_LEFT))&&s->direction!=1)s->direction=3;

    uint32_t speed_steps=s->score/10u;
    uint32_t interval=speed_steps>=20u?60u:140u-speed_steps*4u;
    if((uint32_t)(now-s->last_move_ms)<interval)return;
    s->last_move_ms=now;

    uint16_t head=s->cells[(s->tail+s->length-1u)%SNAKE_CAPACITY];
    int x=head%SNAKE_COLUMNS,y=head/SNAKE_COLUMNS;
    if(s->direction==0)--y;else if(s->direction==1)++x;else if(s->direction==2)++y;else --x;
    if(x<0||x>=(int)SNAKE_COLUMNS||y<0||y>=(int)SNAKE_ROWS){s->dead=true;return;}
    uint16_t next=(uint16_t)(y*SNAKE_COLUMNS+x);
    if(obstacle_at(s,next)){s->dead=true;return;}
    bool eat=next==s->food;
    bool eat_bonus=next==s->bonus_food;
    for(uint16_t i=0;i<s->length;++i) {
        if(s->cells[(s->tail+i)%SNAKE_CAPACITY]==next && (eat||eat_bonus||i!=0u)) { s->dead=true;return; }
    }
    s->cells[(s->tail+s->length)%SNAKE_CAPACITY]=next;
    if(eat) {
        ++s->length;
        if(s->score<=UINT16_MAX-10u)s->score=(uint16_t)(s->score+10u);
        else s->score=UINT16_MAX;
        if(s->score>s->best_score)s->best_score=s->score;
        ++s->foods_eaten;
        place_food(s);
        if(!s->dead&&s->foods_eaten%3u==0u&&s->bonus_food==NO_BONUS_FOOD)
            place_bonus_food(s,now);
    } else if(eat_bonus) {
        ++s->length;
        if(s->score<=UINT16_MAX-50u)s->score=(uint16_t)(s->score+50u);
        else s->score=UINT16_MAX;
        if(s->score>s->best_score)s->best_score=s->score;
        s->bonus_food=NO_BONUS_FOOD;
    } else s->tail=(uint16_t)((s->tail+1u)%SNAKE_CAPACITY);
}

void snake_render(const snake_state_t *s,uint32_t fps) {
    char text[32];
    gfx_clear(C_BG);
    snprintf(text,sizeof(text),"SCORE %u",(unsigned)s->score);gfx_text(4,4,text,C_WHITE,C_BG,1);
    snprintf(text,sizeof(text),"BEST %u",(unsigned)s->best_score);gfx_text(72,4,text,C_GOLD,C_BG,1);
    snprintf(text,sizeof(text),"LV %u",(unsigned)s->level+1u);gfx_text(145,4,text,C_WHITE,C_BG,1);
    snprintf(text,sizeof(text),"%u FPS",(unsigned)fps);gfx_text(190,4,text,C_GREEN,C_BG,1);
    gfx_text(4,18,"ARROWS MOVE  FRUIT +50",C_MUTED,C_BG,1);
    gfx_fill_rect(0,HUD_HEIGHT,DISPLAY_WIDTH,DISPLAY_HEIGHT-HUD_HEIGHT,C_BOARD);
    for(uint8_t x=1;x<SNAKE_COLUMNS;++x)gfx_fill_rect(x*SNAKE_CELL,HUD_HEIGHT,1,DISPLAY_HEIGHT-HUD_HEIGHT,C_GRID);
    for(uint8_t y=1;y<SNAKE_ROWS;++y)gfx_fill_rect(0,HUD_HEIGHT+y*SNAKE_CELL,DISPLAY_WIDTH,1,C_GRID);
    for(uint8_t i=0;i<s->obstacle_count;++i) {
        uint16_t cell=s->obstacles[i];
        int x=(cell%SNAKE_COLUMNS)*SNAKE_CELL,y=HUD_HEIGHT+(cell/SNAKE_COLUMNS)*SNAKE_CELL;
        gfx_fill_rect(x+1,y+1,SNAKE_CELL-2,SNAKE_CELL-2,C_OBSTACLE);
        gfx_fill_rect(x+3,y+3,SNAKE_CELL-6,2,RGB565(175,178,218));
    }
    int fx=(s->food%SNAKE_COLUMNS)*SNAKE_CELL,fy=HUD_HEIGHT+(s->food/SNAKE_COLUMNS)*SNAKE_CELL;
    gfx_fill_rect(fx+2,fy+2,8,8,C_RED);
    if(s->bonus_food!=NO_BONUS_FOOD) {
        int bx=(s->bonus_food%SNAKE_COLUMNS)*SNAKE_CELL;
        int by=HUD_HEIGHT+(s->bonus_food/SNAKE_COLUMNS)*SNAKE_CELL;
        gfx_fill_rect(bx+2,by+2,8,8,C_GOLD);
        gfx_fill_rect(bx+5,by+1,2,3,C_GREEN);
    }
    for(uint16_t i=0;i<s->length;++i) {
        uint16_t cell=s->cells[(s->tail+i)%SNAKE_CAPACITY];
        int x=(cell%SNAKE_COLUMNS)*SNAKE_CELL,y=HUD_HEIGHT+(cell/SNAKE_COLUMNS)*SNAKE_CELL;
        gfx_fill_rect(x+1,y+1,SNAKE_CELL-2,SNAKE_CELL-2,i==s->length-1u?C_HEAD:C_GREEN);
    }
    if(s->dead) {
        gfx_fill_rect(24,126,192,78,C_BG);
        gfx_text(s->won?93:90,140,s->won?"YOU WIN":"GAME OVER",s->won?C_GREEN:C_RED,C_BG,1);
        snprintf(text,sizeof(text),"SCORE %u",(unsigned)s->score);gfx_text(84,159,text,C_WHITE,C_BG,1);
        gfx_text(54,180,"ACTION RESTART  MENU GAMES",C_MUTED,C_BG,1);
    }
}
