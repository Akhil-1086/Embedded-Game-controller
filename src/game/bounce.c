#include "arcade_games.h"
#include "framebuffer.h"
#include "hardware_config.h"
#include <stdio.h>
#include <string.h>

#define TILE 16
#define Q4 16
#define HUD_HEIGHT 32
#define SMALL_RADIUS 6
#define LARGE_RADIUS 9
#define C_SKY RGB565(34,80,126)
#define C_SKY_LIGHT RGB565(65,133,181)
#define C_BRICK RGB565(154,54,52)
#define C_BRICK_LIGHT RGB565(202,91,72)
#define C_STEEL RGB565(98,133,157)
#define C_RED RGB565(231,45,53)
#define C_RED_LIGHT RGB565(255,112,83)
#define C_GOLD RGB565(255,207,58)
#define C_WHITE RGB565(245,247,243)
#define C_MUTED RGB565(178,203,217)
#define C_WATER RGB565(31,148,200)
#define C_SPIKE RGB565(228,229,225)
#define C_EXIT RGB565(73,211,132)
#define C_PANEL RGB565(12,31,50)

static const char *const maps[BOUNCE_LEVEL_COUNT][BOUNCE_MAP_HEIGHT] = {
    {
        "###############", "#............E#", "#.........###.#",
        "#.............#", "#........R....#", "#.......###...#",
        "#.............#", "#...R.........#", "#...###.......#",
        "#.............#", "#........R....#", "#.......###...#",
        "#.............#", "#...R.........#", "#...###.......#",
        "#S.C..........#", "#.............#", "###############"
    },
    {
        "###############", "#............E#", "#.........###.#",
        "#..........R..#", "#.......###...#", "#.............#",
        "#...P........^#", "#......###....#", "#...R.........#",
        "#...###.......#", "#......BBB....#", "#.......R.....#",
        "#.......###...#", "#.............#", "#...R.........#",
        "#SC.###.......#", "#.......~~~~~.#", "###############"
    },
    {
        "###############", "#............E#", "#.........###.#",
        "#..........R..#", "#.......###...#", "#.............#",
        "#..P..........#", "#...^^........#", "#...R.........#",
        "#...###.......#", "#.......BBB...#", "#.......R.....#",
        "#.......###...#", "#..^..........#", "#...R.........#",
        "#S.C....~~~~..#", "#.............#", "###############"
    }
};

static int pixel(int16_t value) {
    return value/Q4;
}

static int radius(const bounce_state_t *s) {
    return s->large?LARGE_RADIUS:SMALL_RADIUS;
}

static void add_score(bounce_state_t *s,uint16_t points) {
    uint32_t score=(uint32_t)s->score+points;
    s->score=(uint16_t)(score>UINT16_MAX?UINT16_MAX:score);
    if(s->score>s->best_score)s->best_score=s->score;
}

static char tile_at(const bounce_state_t *s,int x,int y) {
    if(x<0||x>=(int)BOUNCE_MAP_WIDTH||y<0||y>=(int)BOUNCE_MAP_HEIGHT)return '#';
    return s->tiles[y*BOUNCE_MAP_WIDTH+x];
}

static bool overlaps_tile_type(const bounce_state_t *s,char type) {
    int r=radius(s),x=pixel(s->x),y=pixel(s->y);
    int left=(x-r)/TILE,right=(x+r)/TILE;
    int top=(y-r)/TILE,bottom=(y+r)/TILE;
    for(int ty=top;ty<=bottom;++ty)
        for(int tx=left;tx<=right;++tx)
            if(tile_at(s,tx,ty)==type)return true;
    return false;
}

static bool collides_solid(const bounce_state_t *s,int16_t xq,int16_t yq,int r) {
    int x=pixel(xq),y=pixel(yq);
    int left=(x-r)/TILE,right=(x+r)/TILE;
    int top=(y-r)/TILE,bottom=(y+r)/TILE;
    for(int ty=top;ty<=bottom;++ty) {
        for(int tx=left;tx<=right;++tx) {
            char tile=tile_at(s,tx,ty);
            if(tile=='#'||tile=='B')return true;
        }
    }
    return false;
}

static void break_blocks(bounce_state_t *s,int16_t xq,int16_t yq,int r) {
    if(!s->large)return;
    int x=pixel(xq),y=pixel(yq);
    int left=(x-r)/TILE,right=(x+r)/TILE;
    int top=(y-r)/TILE,bottom=(y+r)/TILE;
    for(int ty=top;ty<=bottom;++ty) {
        for(int tx=left;tx<=right;++tx) {
            if(tile_at(s,tx,ty)=='B') {
                s->tiles[ty*BOUNCE_MAP_WIDTH+tx]='.';
                add_score(s,20);
            }
        }
    }
}

static void try_resize(bounce_state_t *s) {
    bool previous=s->large;
    int previous_radius=radius(s);
    s->large=!s->large;
    int r=radius(s);
    break_blocks(s,s->x,s->y,r);
    if(collides_solid(s,s->x,s->y,r)) {
        if(r>previous_radius) {
            int16_t adjusted_y=(int16_t)(s->y-(r-previous_radius)*Q4);
            if(collides_solid(s,s->x,adjusted_y,r))s->large=previous;
            else s->y=adjusted_y;
        } else s->large=previous;
    }
}

static void load_level(bounce_state_t *s) {
    s->rings_remaining=0;
    s->large=false;
    s->grounded=false;
    s->velocity_x=0;
    s->velocity_y=0;
    s->invulnerability=0;
    for(uint8_t y=0;y<BOUNCE_MAP_HEIGHT;++y) {
        memcpy(&s->tiles[y*BOUNCE_MAP_WIDTH],maps[s->level][y],BOUNCE_MAP_WIDTH);
        for(uint8_t x=0;x<BOUNCE_MAP_WIDTH;++x) {
            char *tile=&s->tiles[y*BOUNCE_MAP_WIDTH+x];
            if(*tile=='R')++s->rings_remaining;
            else if(*tile=='S') {
                s->x=(int16_t)(x*TILE+TILE/2)*Q4;
                s->y=(int16_t)((BOUNCE_MAP_HEIGHT-1u)*TILE-SMALL_RADIUS-1)*Q4;
                s->grounded=true;
                *tile='.';
            }
        }
    }
    s->checkpoint_x=(uint16_t)s->x;
    s->checkpoint_y=(uint16_t)s->y;
}

void bounce_start(bounce_state_t *s) {
    uint16_t best_score=s->best_score;
    *s=(bounce_state_t){0};
    s->best_score=best_score;
    s->lives=3;
    load_level(s);
}

static bool touches_hazard(const bounce_state_t *s) {
    return overlaps_tile_type(s,'^');
}

static bool in_water(const bounce_state_t *s) {
    return overlaps_tile_type(s,'~');
}

static void respawn(bounce_state_t *s) {
    if(s->lives)--s->lives;
    if(!s->lives) {
        s->game_over=true;
        return;
    }
    s->x=(int16_t)s->checkpoint_x;
    s->y=(int16_t)s->checkpoint_y;
    s->velocity_x=0;
    s->velocity_y=0;
    s->grounded=false;
    s->jump_buffer=0;
    s->invulnerability=90;
}

static void move_horizontal(bounce_state_t *s,int r) {
    int16_t next=(int16_t)(s->x+s->velocity_x);
    break_blocks(s,next,s->y,r);
    if(!collides_solid(s,next,s->y,r)) {
        s->x=next;
        return;
    }
    int next_px=pixel(next);
    if(s->velocity_x>0) {
        int tx=(next_px+r)/TILE;
        s->x=(int16_t)(tx*TILE-r-1)*Q4;
    } else if(s->velocity_x<0) {
        int tx=(next_px-r)/TILE;
        s->x=(int16_t)((tx+1)*TILE+r)*Q4;
    }
    s->velocity_x=0;
}

static void move_vertical(bounce_state_t *s,int r) {
    int16_t next=(int16_t)(s->y+s->velocity_y);
    break_blocks(s,s->x,next,r);
    if(!collides_solid(s,s->x,next,r)) {
        s->y=next;
        s->grounded=false;
        return;
    }
    int next_py=pixel(next);
    if(s->velocity_y>0) {
        int ty=(next_py+r)/TILE;
        s->y=(int16_t)(ty*TILE-r-1)*Q4;
        s->grounded=true;
    } else if(s->velocity_y<0) {
        int ty=(next_py-r)/TILE;
        s->y=(int16_t)((ty+1)*TILE+r)*Q4;
        s->grounded=false;
    }
    s->velocity_y=0;
}

static void check_interactions(bounce_state_t *s) {
    if(touches_hazard(s)) {
        respawn(s);
        return;
    }
    int r=radius(s),x=pixel(s->x),y=pixel(s->y);
    int left=(x-r)/TILE,right=(x+r)/TILE;
    int top=(y-r)/TILE,bottom=(y+r)/TILE;
    for(int ty=top;ty<=bottom;++ty) {
        for(int tx=left;tx<=right;++tx) {
            char *tile=&s->tiles[ty*BOUNCE_MAP_WIDTH+tx];
            if(*tile=='R') {
                *tile='.';
                if(s->rings_remaining)--s->rings_remaining;
                add_score(s,50);
            } else if(*tile=='C') {
                *tile='c';
                s->checkpoint_x=(uint16_t)(tx*TILE+TILE/2)*Q4;
                s->checkpoint_y=(uint16_t)(ty*TILE+TILE/2)*Q4;
                add_score(s,100);
            } else if(*tile=='P') {
                *tile='.';
                try_resize(s);
            }
        }
    }
    if(s->rings_remaining==0&&overlaps_tile_type(s,'E')) {
        if(s->level+1u>=BOUNCE_LEVEL_COUNT)s->won=true;
        else {
            ++s->level;
            load_level(s);
        }
    }
}

void bounce_update(bounce_state_t *s,const button_state_t *b) {
    if(s->game_over||s->won) {
        if(b->pressed&(1u<<BUTTON_ACTION))bounce_start(s);
        return;
    }
    if(s->invulnerability)--s->invulnerability;
    if((b->held&(1u<<BUTTON_LEFT))&&!(b->held&(1u<<BUTTON_RIGHT)))
        s->velocity_x=s->large?-22:-30;
    else if((b->held&(1u<<BUTTON_RIGHT))&&!(b->held&(1u<<BUTTON_LEFT)))
        s->velocity_x=s->large?22:30;
    else {
        s->velocity_x=(int16_t)(s->velocity_x*3/4);
        if(s->velocity_x>-3&&s->velocity_x<3)s->velocity_x=0;
    }
    if(b->pressed&(1u<<BUTTON_ACTION))try_resize(s);
    if(b->pressed&(1u<<BUTTON_UP))s->jump_buffer=8;
    else if(s->jump_buffer)--s->jump_buffer;
    if(s->jump_buffer&&s->grounded) {
        s->velocity_y=-136;
        s->grounded=false;
        s->jump_buffer=0;
    }

    bool water=in_water(s);
    if(water&&!s->large) {
        s->velocity_y=(int16_t)(s->velocity_y-3);
        if(s->velocity_y>20)s->velocity_y=20;
        if(s->velocity_y<-42)s->velocity_y=-42;
    } else {
        s->velocity_y=(int16_t)(s->velocity_y+(water?3:7));
        int max_fall=water?42:80;
        if(s->velocity_y>max_fall)s->velocity_y=(int16_t)max_fall;
    }
    int r=radius(s);
    move_horizontal(s,r);
    move_vertical(s,r);
    if(!s->invulnerability)check_interactions(s);
}

static void draw_tile(const bounce_state_t *s,int col,int row) {
    char tile=tile_at(s,col,row);
    int x=col*TILE,y=HUD_HEIGHT+row*TILE;
    if(tile=='#') {
        gfx_fill_rect(x,y,TILE,TILE,C_BRICK);
        gfx_fill_rect(x,y,TILE,2,C_BRICK_LIGHT);
        gfx_fill_rect(x+7,y+2,1,6,C_PANEL);
        gfx_fill_rect(x+2,y+9,12,1,C_PANEL);
    } else if(tile=='B') {
        gfx_fill_rect(x+1,y+1,TILE-2,TILE-2,C_BRICK_LIGHT);
        gfx_fill_rect(x+3,y+4,TILE-6,2,C_GOLD);
    } else if(tile=='R') {
        gfx_fill_rect(x+3,y+2,10,12,C_GOLD);
        gfx_fill_rect(x+6,y+5,4,6,C_SKY);
    } else if(tile=='^') {
        for(int i=0;i<4;++i)gfx_fill_rect(x+i*4,y+12-i*3,4,4+i*3,C_SPIKE);
    } else if(tile=='~') {
        gfx_fill_rect(x,y+4,TILE,TILE-4,C_WATER);
        gfx_fill_rect(x+2,y+5,5,1,C_SKY_LIGHT);
        gfx_fill_rect(x+10,y+9,4,1,C_SKY_LIGHT);
    } else if(tile=='P') {
        gfx_fill_rect(x+2,y+2,TILE-4,TILE-4,C_GOLD);
        gfx_fill_rect(x+5,y+5,TILE-10,TILE-10,C_RED);
    } else if(tile=='C'||tile=='c') {
        gfx_fill_rect(x+7,y+3,2,12,C_WHITE);
        gfx_fill_rect(x+9,y+3,6,5,tile=='c'?C_EXIT:C_GOLD);
    } else if(tile=='E') {
        gfx_fill_rect(x+3,y+1,TILE-6,TILE-1,s->rings_remaining?C_STEEL:C_EXIT);
        gfx_fill_rect(x+6,y+5,TILE-12,8,C_PANEL);
        gfx_fill_rect(x+10,y+9,2,2,C_GOLD);
    }
}

static void draw_ball(const bounce_state_t *s) {
    if(s->invulnerability&&(s->invulnerability&4u))return;
    int r=radius(s),x=pixel(s->x),y=HUD_HEIGHT+pixel(s->y);
    gfx_fill_rect(x-r,y-r,2*r+1,2*r+1,C_RED);
    gfx_fill_rect(x-r+2,y-r+2,4,3,C_RED_LIGHT);
}

void bounce_render(const bounce_state_t *s,uint32_t fps) {
    char text[32];
    gfx_clear(C_SKY);
    gfx_fill_rect(0,0,DISPLAY_WIDTH,HUD_HEIGHT,C_PANEL);
    snprintf(text,sizeof(text),"BOUNCE  L%u R%u",(unsigned)s->level+1u,(unsigned)s->rings_remaining);
    gfx_text(4,3,text,C_WHITE,C_PANEL,1);
    snprintf(text,sizeof(text),"LIFE %u",(unsigned)s->lives);
    gfx_text(106,3,text,C_GOLD,C_PANEL,1);
    gfx_text(153,3,s->large?"BIG":"SMALL",C_RED_LIGHT,C_PANEL,1);
    snprintf(text,sizeof(text),"%u FPS",(unsigned)fps);
    gfx_text(200,3,text,C_MUTED,C_PANEL,1);
    snprintf(text,sizeof(text),"S%u BEST %u",(unsigned)s->score,(unsigned)s->best_score);
    gfx_text(4,18,text,C_WHITE,C_PANEL,1);
    gfx_text(110,18,"UP JUMP  ACT SIZE",C_MUTED,C_PANEL,1);

    for(int row=0;row<(int)BOUNCE_MAP_HEIGHT;++row)
        for(int col=0;col<(int)BOUNCE_MAP_WIDTH;++col)
            draw_tile(s,col,row);
    draw_ball(s);
    if(s->game_over||s->won) {
        gfx_fill_rect(20,124,200,82,C_PANEL);
        gfx_fill_rect(20,124,200,3,s->won?C_EXIT:C_RED);
        gfx_text(s->won?99:86,139,s->won?"YOU WIN":"GAME OVER",s->won?C_EXIT:C_RED,C_PANEL,1);
        snprintf(text,sizeof(text),"SCORE %u",(unsigned)s->score);
        gfx_text(85,159,text,C_WHITE,C_PANEL,1);
        gfx_text(61,181,"ACTION RETRY  MENU EXIT",C_MUTED,C_PANEL,1);
    }
}
