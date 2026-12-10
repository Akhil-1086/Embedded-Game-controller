#include "game.h"
#include "framebuffer.h"
#include "hardware_config.h"
#include "performance.h"
#include "sprites.h"
#include "storage.h"
#include "tile_art.h"
#include <stdio.h>
#include <string.h>

#define C_BG RGB565(10,15,28)
#define C_GOLD RGB565(255,196,55)
#define C_DIAMOND RGB565(55,222,230)
#define C_TRAP RGB565(205,66,75)
#define C_EXIT RGB565(66,210,127)
#define C_WHITE RGB565(238,242,252)
#define C_MUTED RGB565(134,150,177)

extern void levels_load(uint8_t, uint8_t [MAP_ROWS][MAP_COLUMNS], uint8_t *, uint8_t *, uint8_t *, uint8_t *);

static void load_level(game_state_t *g) {
    levels_load(g->level, g->map, &g->player_x, &g->player_y, &g->enemy_x, &g->enemy_y);
    g->diamonds=0; g->keys=0;
    g->enemy_target_x=g->enemy_x; g->enemy_target_y=g->enemy_y;
    g->enemy_last_seen_ms=0; g->last_enemy_ms=0; g->enemy_alerted=false;
    for (uint8_t y=0;y<MAP_ROWS;++y) for (uint8_t x=0;x<MAP_COLUMNS;++x) if(g->map[y][x]==TILE_DIAMOND) ++g->diamonds;
}
static void add_score(game_state_t *g,uint16_t amount) { uint32_t score=(uint32_t)g->score+amount;g->score=score>65535u?65535u:(uint16_t)score; }
void game_init(game_state_t *g,uint16_t treasure_best,uint16_t snake_best,uint16_t bounce_best) {
    *g=(game_state_t){0}; g->screen=SCREEN_PICKER; g->lives=3; g->high_score=treasure_best;
    g->snake.best_score=snake_best;g->bounce.best_score=bounce_best;
    g->sound_enabled=true; g->debug_overlay=false; g->continue_available=false;
}
static void start_game(game_state_t *g) {
    g->score=0; g->lives=3; g->level=0; g->continue_available=true; g->screen=SCREEN_PLAY;
    g->damage_recent=false; g->player_facing=PLAYER_FACE_DOWN; g->player_walk_frame=0;
    load_level(g);
}
static void finish_run(game_state_t *g) {
    g->continue_available=false;
    if(g->score>g->high_score){g->high_score=g->score;storage_save_high_score(g->score);}
}
static void save_best_score(game_state_t *g) {
    if(g->score>g->high_score){g->high_score=g->score;storage_save_high_score(g->score);}
}
static void save_snake_best(game_state_t *g) {
    storage_save_game_high_score(STORAGE_SCORE_SNAKE,g->snake.best_score);
}
static void save_bounce_best(game_state_t *g) {
    storage_save_game_high_score(STORAGE_SCORE_BOUNCE,g->bounce.best_score);
}
static bool can_continue(const game_state_t *g) {
    if(g->game_menu_game==0u)return g->continue_available;
    if(g->game_menu_game==1u)return g->snake_started;
    return g->bounce_started;
}
static game_screen_t resume_screen(const game_state_t *g) {
    if(g->game_menu_game==0u)return SCREEN_PLAY;
    if(g->game_menu_game==1u)return SCREEN_SNAKE;
    return SCREEN_BOUNCE;
}
static void open_game_menu(game_state_t *g,uint8_t game,game_screen_t return_screen) {
    g->game_menu_game=game;
    g->menu_return_screen=return_screen;
    g->menu_selection=0;
    g->screen=SCREEN_GAME_MENU;
}
static void damage_player(game_state_t *g, uint32_t now) {
    if (g->damage_recent && (uint32_t)(now-g->last_damage_ms)<900) return;
    g->damage_recent=true;g->last_damage_ms=now; if(g->lives) --g->lives; g->sound_event=SFX_DAMAGE;
    if (!g->lives) { g->screen=SCREEN_GAME_OVER;g->sound_event=SFX_GAME_OVER;finish_run(g); }
}
static void damage_from_enemy(game_state_t *g,uint32_t now) { damage_player(g,now);if(g->lives)g->sound_event=SFX_ENEMY; }
static bool tile_blocks(uint8_t t) { return t==TILE_WALL || t==TILE_DOOR; }
static void move_player(game_state_t *g, int dx, int dy, uint32_t now) {
    if (dx < 0) g->player_facing=PLAYER_FACE_LEFT;
    else if (dx > 0) g->player_facing=PLAYER_FACE_RIGHT;
    else if (dy < 0) g->player_facing=PLAYER_FACE_UP;
    else if (dy > 0) g->player_facing=PLAYER_FACE_DOWN;
    int x=(int)g->player_x+dx, y=(int)g->player_y+dy;
    if(x<1||x>=MAP_COLUMNS-1||y<1||y>=MAP_ROWS-1) return;
    uint8_t *tile=&g->map[y][x];
    if(*tile==TILE_DOOR) { if(!g->keys) return; --g->keys; *tile=TILE_FLOOR; add_score(g,20); g->sound_event=SFX_DOOR; }
    if(tile_blocks(*tile)) return;
    g->player_x=(uint8_t)x; g->player_y=(uint8_t)y;
    g->player_walk_frame^=1u;
    switch(*tile) {
        case TILE_DIAMOND: add_score(g,100); --g->diamonds; *tile=TILE_FLOOR; g->sound_event=SFX_DIAMOND; break;
        case TILE_COIN: add_score(g,10); *tile=TILE_FLOOR; g->sound_event=SFX_COIN; break;
        case TILE_KEY: ++g->keys; *tile=TILE_FLOOR; add_score(g,5); g->sound_event=SFX_COIN; break;
        case TILE_TRAP: damage_player(g,now); break;
        case TILE_EXIT:
            if(!g->diamonds) {
                add_score(g,(uint16_t)(g->lives*25)); g->sound_event=SFX_LEVEL;
                if(g->level==2) {g->screen=SCREEN_VICTORY;finish_run(g);}
                else g->screen=SCREEN_LEVEL_DONE;
            }
            break;
        default: break;
    }
}
static uint8_t enemy_detection_radius(uint8_t level) {
    static const uint8_t radius[] = {7, 9, 12};
    return radius[level < 3u ? level : 2u];
}

static uint32_t enemy_step_interval(uint8_t level) {
    static const uint16_t interval[] = {500, 390, 300};
    return interval[level < 3u ? level : 2u];
}

static uint32_t enemy_memory_ms(uint8_t level) {
    static const uint16_t memory[] = {900, 1500, 2200};
    return memory[level < 3u ? level : 2u];
}

static bool enemy_sees_player(const game_state_t *g) {
    int x0=g->enemy_x, y0=g->enemy_y;
    const int x1=g->player_x, y1=g->player_y;
    int dx=x1>x0?x1-x0:x0-x1;
    int dy=y1>y0?y1-y0:y0-y1;
    if(dx+dy>enemy_detection_radius(g->level))return false;

    int sx=x0<x1?1:-1, sy=y0<y1?1:-1;
    int error=dx-dy;
    while(x0!=x1||y0!=y1) {
        int twice=2*error;
        if(twice>-dy){error-=dy;x0+=sx;}
        if(twice<dx){error+=dx;y0+=sy;}
        if((x0!=x1||y0!=y1)&&tile_blocks(g->map[y0][x0]))return false;
    }
    return true;
}

static bool enemy_can_enter(const game_state_t *g,int x,int y) {
    if(x<=0||x>=MAP_COLUMNS-1||y<=0||y>=MAP_ROWS-1)return false;
    uint8_t tile=g->map[y][x];
    return !tile_blocks(tile)&&tile!=TILE_TRAP;
}

/* A small breadth-first search gives the enemy a real shortest route around walls. */
static bool enemy_find_step(const game_state_t *g,uint8_t target_x,uint8_t target_y,
                            uint8_t *step_x,uint8_t *step_y) {
    enum { CELL_COUNT=MAP_ROWS*MAP_COLUMNS, UNSEEN=0xff, AT_START=0xfe };
    static uint16_t queue[CELL_COUNT];
    static uint8_t first_direction[CELL_COUNT];
    static const int8_t dx[4]={0,1,0,-1};
    static const int8_t dy[4]={-1,0,1,0};
    if(target_x>=MAP_COLUMNS||target_y>=MAP_ROWS)return false;

    memset(first_direction,UNSEEN,sizeof(first_direction));
    uint16_t start=(uint16_t)(g->enemy_y*MAP_COLUMNS+g->enemy_x);
    uint16_t target=(uint16_t)(target_y*MAP_COLUMNS+target_x);
    first_direction[start]=AT_START;
    uint16_t head=0,tail=0;
    queue[tail++]=start;
    while(head<tail&&first_direction[target]==UNSEEN) {
        uint16_t current=queue[head++];
        int x=current%MAP_COLUMNS,y=current/MAP_COLUMNS;
        for(uint8_t turn=0;turn<4u;++turn) {
            uint8_t direction=(uint8_t)((turn+g->frame_count)&3u);
            int nx=x+dx[direction],ny=y+dy[direction];
            if(!enemy_can_enter(g,nx,ny))continue;
            uint16_t next=(uint16_t)(ny*MAP_COLUMNS+nx);
            if(first_direction[next]!=UNSEEN)continue;
            first_direction[next]=current==start?direction:first_direction[current];
            queue[tail++]=next;
            if(next==target)break;
        }
    }
    if(first_direction[target]==UNSEEN||first_direction[target]==AT_START)return false;
    uint8_t direction=first_direction[target];
    *step_x=(uint8_t)((int)g->enemy_x+dx[direction]);
    *step_y=(uint8_t)((int)g->enemy_y+dy[direction]);
    return true;
}

static void move_enemy(game_state_t *g,uint32_t now) {
    if(g->screen!=SCREEN_PLAY)return;

    if(enemy_sees_player(g)) {
        g->enemy_alerted=true;
        g->enemy_target_x=g->player_x; g->enemy_target_y=g->player_y;
        g->enemy_last_seen_ms=now;
    } else if(g->enemy_alerted&&
              (uint32_t)(now-g->enemy_last_seen_ms)>enemy_memory_ms(g->level)) {
        g->enemy_alerted=false;
    }

    if((uint32_t)(now-g->last_enemy_ms)<enemy_step_interval(g->level))return;
    g->last_enemy_ms=now;
    if(g->enemy_alerted) {
        uint8_t next_x,next_y;
        if(enemy_find_step(g,g->enemy_target_x,g->enemy_target_y,&next_x,&next_y)) {
            g->enemy_x=next_x; g->enemy_y=next_y;
        }
    }
    if(g->enemy_x==g->player_x&&g->enemy_y==g->player_y)damage_from_enemy(g,now);
}
void game_update(game_state_t *g,const button_state_t *b,uint32_t now) {
    g->sound_event=SFX_NONE;
    bool action=(b->pressed&(1u<<BUTTON_ACTION))!=0;
    bool menu=(b->pressed&(1u<<BUTTON_MENU))!=0;
    bool up=((b->pressed|b->repeated)&(1u<<BUTTON_UP))!=0;
    bool down=((b->pressed|b->repeated)&(1u<<BUTTON_DOWN))!=0;
    if(g->screen==SCREEN_PICKER) {
        if(up&&g->menu_selection) --g->menu_selection;
        if(down&&g->menu_selection<2) ++g->menu_selection;
        if(action)open_game_menu(g,g->menu_selection,SCREEN_PICKER);
    } else if(g->screen==SCREEN_GAME_MENU) {
        if(up&&g->menu_selection)--g->menu_selection;
        if(down&&g->menu_selection<6u)++g->menu_selection;
        if(menu)g->screen=SCREEN_PICKER;
        else if(action)switch(g->menu_selection) {
            case 0:
                if(can_continue(g))g->screen=g->menu_return_screen==SCREEN_PICKER?resume_screen(g):g->menu_return_screen;
                break;
            case 1:
                if(g->game_menu_game==0u) {
                    save_best_score(g);
                    start_game(g);
                } else if(g->game_menu_game==1u) {
                    g->snake_selected_level=g->snake.level;
                    g->screen=SCREEN_SNAKE_SELECT;
                } else {
                    save_bounce_best(g);
                    bounce_start(&g->bounce);
                    g->bounce_started=true;
                    g->screen=SCREEN_BOUNCE;
                }
                break;
            case 2:g->sound_enabled=!g->sound_enabled;break;
            case 3:g->sleep_requested=true;break;
            case 4:g->screen=SCREEN_SCORES;break;
            case 5:g->menu_selection=0;g->screen=SCREEN_SETTINGS;break;
            case 6:g->screen=SCREEN_PICKER;break;
        }
    } else if(g->screen==SCREEN_SNAKE_SELECT) {
        if(menu)g->screen=SCREEN_GAME_MENU;
        else if(up&&g->snake_selected_level) --g->snake_selected_level;
        else if(down&&g->snake_selected_level<2u) ++g->snake_selected_level;
        else if(action) {
            snake_start(&g->snake,now,g->snake_selected_level);
            g->snake_started=true;
            g->screen=SCREEN_SNAKE;
        }
    } else if(g->screen==SCREEN_SNAKE) {
        if(menu) {
            save_snake_best(g);
            open_game_menu(g,1u,SCREEN_SNAKE);
        } else {
            uint16_t old_score=g->snake.score;
            bool was_dead=g->snake.dead;
            snake_update(&g->snake,b,now);
            if(g->snake.score>old_score)g->sound_event=SFX_COLLECT;
            if(g->snake.dead&&!was_dead)save_snake_best(g);
        }
    } else if(g->screen==SCREEN_BOUNCE) {
        if(menu) {
            save_bounce_best(g);
            open_game_menu(g,2u,SCREEN_BOUNCE);
        } else {
            uint16_t old_score=g->bounce.score;
            bool was_finished=g->bounce.game_over||g->bounce.won;
            bounce_update(&g->bounce,b);
            if(g->bounce.score>old_score)g->sound_event=SFX_COLLECT;
            if((g->bounce.game_over||g->bounce.won)&&!was_finished)save_bounce_best(g);
        }
    } else if(g->screen==SCREEN_PLAY) {
        if(menu) {
            save_best_score(g);
            open_game_menu(g,0u,SCREEN_PLAY);
        } else {
            if((uint32_t)(now-g->last_move_ms)>=135) {
                int dx=0,dy=0;
                if((b->pressed|b->repeated)&(1u<<BUTTON_UP))dy=-1;
                else if((b->pressed|b->repeated)&(1u<<BUTTON_DOWN))dy=1;
                else if((b->pressed|b->repeated)&(1u<<BUTTON_LEFT))dx=-1;
                else if((b->pressed|b->repeated)&(1u<<BUTTON_RIGHT))dx=1;
                if(dx||dy){move_player(g,dx,dy,now);g->last_move_ms=now;}
            }
            if(g->enemy_x==g->player_x&&g->enemy_y==g->player_y)damage_from_enemy(g,now);
            move_enemy(g,now);
        }
    } else if(g->screen==SCREEN_PAUSE) {
        if(up&&g->menu_selection) --g->menu_selection;
        if(down&&g->menu_selection<4) ++g->menu_selection;
        if(menu)open_game_menu(g,0u,SCREEN_PLAY);
        if(action) switch(g->menu_selection) {
            case 0:g->screen=SCREEN_PLAY;break;
            case 1:load_level(g);g->screen=SCREEN_PLAY;break;
            case 2:g->sleep_requested=true;break;
            case 3:save_best_score(g);open_game_menu(g,0u,SCREEN_PLAY);break;
        }
    } else if(g->screen==SCREEN_LEVEL_DONE) {
        if(menu){save_best_score(g);open_game_menu(g,0u,SCREEN_LEVEL_DONE);}
        else if(action){++g->level;load_level(g);g->screen=SCREEN_PLAY;}
    } else if(g->screen==SCREEN_GAME_OVER||g->screen==SCREEN_VICTORY) {
        if(menu)open_game_menu(g,0u,g->screen);
        else if(action){if(g->screen==SCREEN_GAME_OVER)start_game(g);else {g->screen=SCREEN_PICKER;g->menu_selection=0;}}
    } else if(g->screen==SCREEN_SCORES) {
        if(action||menu)g->screen=SCREEN_GAME_MENU;
    } else if(g->screen==SCREEN_SETTINGS) {
        if(up)g->menu_selection=(g->menu_selection+2)%3;
        if(down)g->menu_selection=(g->menu_selection+1)%3;
        if(action) {if(g->menu_selection==0)g->debug_overlay=!g->debug_overlay;else if(g->menu_selection==1)g->sound_enabled=!g->sound_enabled;else g->screen=SCREEN_GAME_MENU;}
        if(menu)g->screen=SCREEN_GAME_MENU;
    }
    ++g->frame_count;
}
uint16_t game_current_high_score(const game_state_t *g){return g->high_score;}

static const uint16_t *tile_art_for(const game_state_t *g,uint8_t tile) {
    switch(tile) {
        case TILE_WALL: return tile_get_asset(g->level==0?1:2);
        case TILE_DIAMOND: return tile_get_asset(10);
        case TILE_COIN: return tile_get_asset(9);
        case TILE_KEY: return tile_get_asset(8);
        case TILE_DOOR: return tile_get_asset(4);
        case TILE_TRAP: return tile_get_asset(7);
        case TILE_EXIT: return tile_get_asset(6);
        default: return tile_get_asset(3);
    }
}
static void draw_tile_pixels(int x,int y,const uint16_t *pixels) {
    for(int py=0;py<TILE_SIZE;++py) for(int px=0;px<TILE_SIZE;++px) {
        uint16_t color=pixels[py*TILE_SIZE+px];
        if(color!=GAME_ART_TRANSPARENT) gfx_pixel(x+px,y+py,color);
    }
}
static void tile_draw(const game_state_t *g,uint8_t tile,int x,int y) {
    const uint16_t *floor=tile_get_asset(3);
    draw_tile_pixels(x,y,floor);
    if(tile!=TILE_FLOOR) draw_tile_pixels(x,y,tile_art_for(g,tile));
}
static void centered(const char *text,int y,uint16_t fg) {
    int w=0;for(const char*p=text;*p;++p)w+=6;
    gfx_text((DISPLAY_WIDTH-w)/2,y,text,fg,C_BG,1);
}
#define MAP_ORIGIN_X ((DISPLAY_WIDTH-(MAP_COLUMNS*TILE_SIZE))/2)

void game_render(const game_state_t *g) {
    if(g->screen==SCREEN_SNAKE) { snake_render(&g->snake,performance_fps());return; }
    if(g->screen==SCREEN_BOUNCE) { bounce_render(&g->bounce,performance_fps());return; }
    gfx_clear(C_BG);
    if(g->screen==SCREEN_PICKER) {
        gfx_fill_rect(12,50,216,220,RGB565(19,28,45));gfx_fill_rect(12,50,216,5,C_GOLD);
        centered("TREASURE ARCADE",72,C_GOLD);
        const char *items[]={"TREASURE QUEST","SNAKE","BOUNCE"};
        for(unsigned i=0;i<3;++i) {
            int y=124+(int)i*38;
            uint16_t bg=i==g->menu_selection?RGB565(43,58,82):C_BG;
            if(i==g->menu_selection)gfx_fill_rect(30,y,180,24,bg);
            int width=0;for(const char*p=items[i];*p;++p)width+=6;
            gfx_text((DISPLAY_WIDTH-width)/2,y+8,items[i],i==g->menu_selection?C_GOLD:C_WHITE,bg,1);
        }
        centered("UP DOWN  ACTION SELECT",236,C_MUTED);
        return;
    }
    if(g->screen==SCREEN_SNAKE_SELECT) {
        const char *levels[]={"LEVEL 1  OPEN", "LEVEL 2  WALLS", "LEVEL 3  MAZE"};
        gfx_fill_rect(12,50,216,220,RGB565(19,28,45));
        gfx_fill_rect(12,50,216,5,C_GOLD);
        centered("CHOOSE SNAKE LEVEL",76,C_GOLD);
        for(unsigned i=0;i<3;++i) {
            int y=116+(int)i*34;
            uint16_t bg=i==g->snake_selected_level?RGB565(43,58,82):C_BG;
            if(i==g->snake_selected_level)gfx_fill_rect(28,y,184,24,bg);
            int width=(int)strlen(levels[i])*6;
            gfx_text((DISPLAY_WIDTH-width)/2,y+8,levels[i],
                     i==g->snake_selected_level?C_GOLD:C_WHITE,bg,1);
        }
        centered("LEVEL 2 ADDS 10 WALL TILES",227,C_MUTED);
        centered("LEVEL 3 ADDS MORE WALLS",241,C_MUTED);
        centered("ACTION START  MENU BACK",255,C_WHITE);
        return;
    }
    if(g->screen==SCREEN_GAME_MENU) {
        const char *names[]={"TREASURE QUEST","SNAKE","BOUNCE"};
        const char *items[]={"CONTINUE","NEW GAME",g->sound_enabled?"MUSIC ON":"MUSIC OFF",
                             "SLEEP","BEST SCORES","SETTINGS","BACK"};
        char title[32];
        snprintf(title,sizeof(title),"%s OPTIONS",names[g->game_menu_game<3u?g->game_menu_game:0u]);
        gfx_fill_rect(12,48,216,224,RGB565(19,28,45));
        gfx_fill_rect(12,48,216,5,C_GOLD);
        centered(title,61,C_GOLD);
        for(unsigned i=0;i<7;++i) {
            int y=84+(int)i*23;
            bool selected=i==g->menu_selection;
            bool disabled=i==0u&&!can_continue(g);
            uint16_t bg=selected?RGB565(43,58,82):C_BG;
            if(selected)gfx_fill_rect(30,y,180,20,bg);
            int width=(int)strlen(items[i])*6;
            uint16_t fg=disabled?C_MUTED:(selected?C_GOLD:C_WHITE);
            gfx_text((DISPLAY_WIDTH-width)/2,y+6,items[i],fg,bg,1);
        }
        centered("UP DOWN SELECT  MENU BACK",251,C_MUTED);
        return;
    }
    if(g->screen==SCREEN_PLAY||g->screen==SCREEN_PAUSE||g->screen==SCREEN_LEVEL_DONE) {
        char hud[48];
        snprintf(hud,sizeof(hud),"SCORE %u",(unsigned)g->score);gfx_text(4,3,hud,C_WHITE,C_BG,1);
        snprintf(hud,sizeof(hud),"%lu FPS",(unsigned long)performance_fps());gfx_text(150,3,hud,C_EXIT,C_BG,1);
        snprintf(hud,sizeof(hud),"LV %u",(unsigned)g->level+1u);gfx_text(204,3,hud,C_DIAMOND,C_BG,1);
        snprintf(hud,sizeof(hud),"D %u L %u K %u",(unsigned)g->diamonds,(unsigned)g->lives,(unsigned)g->keys);gfx_text(4,17,hud,C_GOLD,C_BG,1);
        snprintf(hud,sizeof(hud),"BEST %u",(unsigned)(g->score>g->high_score?g->score:g->high_score));gfx_text(120,17,hud,C_WHITE,C_BG,1);
        for(uint8_t y=0;y<MAP_ROWS;++y)for(uint8_t x=0;x<MAP_COLUMNS;++x)
            tile_draw(g,g->map[y][x],MAP_ORIGIN_X+x*TILE_SIZE,HUD_HEIGHT+y*TILE_SIZE);
        sprite_draw_enemy(MAP_ORIGIN_X+g->enemy_x*TILE_SIZE,HUD_HEIGHT+g->enemy_y*TILE_SIZE,(uint8_t)(g->frame_count>>3));
        sprite_draw_player(MAP_ORIGIN_X+g->player_x*TILE_SIZE,HUD_HEIGHT+g->player_y*TILE_SIZE,g->player_facing,g->player_walk_frame);
        if(g->debug_overlay) {
            performance_stats_t p=performance_get();
            gfx_fill_rect(MAP_ORIGIN_X+4,HUD_HEIGHT+4,128,30,C_BG);
            snprintf(hud,sizeof(hud),"FPS %lu FR%lu",(unsigned long)p.fps,(unsigned long)(p.frame_us/1000));gfx_text(MAP_ORIGIN_X+6,HUD_HEIGHT+6,hud,C_WHITE,C_BG,1);
            snprintf(hud,sizeof(hud),"R%lu D%lu PX%lu",(unsigned long)(p.render_us/1000),(unsigned long)(p.dma_us/1000),(unsigned long)p.display_pixels);gfx_text(MAP_ORIGIN_X+6,HUD_HEIGHT+16,hud,C_GOLD,C_BG,1);
        }
        if(g->screen==SCREEN_PAUSE) {
            const char *items[]={"RESUME","RESTART LEVEL","SLEEP","MAIN MENU"};
            gfx_fill_rect(20,108,200,112,C_BG);centered("PAUSED",120,C_GOLD);
            for(unsigned i=0;i<4;++i){uint16_t bg=i==g->menu_selection?RGB565(43,58,82):C_BG;if(i==g->menu_selection)gfx_fill_rect(40,143+i*20,160,16,bg);gfx_text(48,147+i*20,items[i],i==g->menu_selection?C_GOLD:C_WHITE,bg,1);}
        } else if(g->screen==SCREEN_LEVEL_DONE) {
            char msg[32];gfx_fill_rect(14,128,212,72,C_BG);centered("LEVEL CLEAR",138,C_GOLD);snprintf(msg,sizeof(msg),"LEVEL %u SCORE %u",(unsigned)g->level+1u,(unsigned)g->score);centered(msg,158,C_WHITE);centered("ACTION TO CONTINUE",178,C_WHITE);
        }
    } else {
        gfx_fill_rect(16,60,208,204,RGB565(19,28,45));
        gfx_fill_rect(16,60,208,5,C_GOLD);
        if(g->screen==SCREEN_SETTINGS) {
            centered("SETTINGS",82,C_GOLD);
            const char*items[]={g->debug_overlay?"DEBUG ON":"DEBUG OFF",g->sound_enabled?"MUSIC ON":"MUSIC OFF","BACK"};
            for(unsigned i=0;i<3;++i){uint16_t bg=i==g->menu_selection?RGB565(43,58,82):C_BG;if(i==g->menu_selection)gfx_fill_rect(42,135+i*34,156,20,bg);gfx_text(58,142+i*34,items[i],i==g->menu_selection?C_GOLD:C_WHITE,bg,1);}
        } else if(g->screen==SCREEN_SCORES) {
            centered("BEST SCORES",92,C_GOLD);
            char score[32];
            snprintf(score,sizeof(score),"TREASURE %u",(unsigned)g->high_score);centered(score,126,C_WHITE);
            snprintf(score,sizeof(score),"SNAKE %u",(unsigned)g->snake.best_score);centered(score,151,C_WHITE);
            snprintf(score,sizeof(score),"BOUNCE %u",(unsigned)g->bounce.best_score);centered(score,176,C_WHITE);
            centered("ACTION OR MENU BACK",218,C_MUTED);
        } else if(g->screen==SCREEN_GAME_OVER||g->screen==SCREEN_VICTORY) {
            centered(g->screen==SCREEN_VICTORY?"DUNGEON CLEARED":"GAME OVER",104,g->screen==SCREEN_VICTORY?C_EXIT:C_TRAP);
            char score[32];snprintf(score,sizeof(score),"SCORE %u",g->score);centered(score,152,C_WHITE);snprintf(score,sizeof(score),"BEST %u",g->high_score);centered(score,176,C_GOLD);centered(g->screen==SCREEN_GAME_OVER?"ACTION RESTART MENU":"ACTION FOR MENU",218,C_MUTED);
        }
    }
}
