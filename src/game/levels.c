#include "game.h"
#include "hardware_config.h"

typedef struct { uint8_t x, y; tile_t tile; } placement_t;
typedef struct { uint8_t px, py, ex, ey; const placement_t *items; uint8_t count; } level_def_t;

/* Three authored layouts. Coordinates are tile coordinates, never generated at runtime. */
static const placement_t level1[] = {
    {3,2,TILE_DIAMOND},{5,2,TILE_COIN},{11,2,TILE_KEY},{10,3,TILE_DIAMOND},
    {4,4,TILE_WALL},{5,4,TILE_WALL},{6,4,TILE_WALL},{3,5,TILE_TRAP},{11,5,TILE_COIN},
    {2,8,TILE_DIAMOND},{5,8,TILE_WALL},{6,8,TILE_WALL},{7,8,TILE_WALL},{8,8,TILE_DOOR},
    {5,9,TILE_COIN},{9,10,TILE_TRAP},{10,12,TILE_DIAMOND},{4,14,TILE_TRAP},{8,15,TILE_COIN},{12,16,TILE_EXIT}
};
static const placement_t level2[] = {
    {2,2,TILE_COIN},{9,2,TILE_WALL},{10,2,TILE_WALL},{11,2,TILE_KEY},
    {3,3,TILE_DIAMOND},{8,4,TILE_TRAP},{7,5,TILE_WALL},{8,5,TILE_WALL},{9,5,TILE_WALL},{10,5,TILE_DIAMOND},
    {11,7,TILE_COIN},{4,8,TILE_WALL},{5,8,TILE_WALL},{6,8,TILE_WALL},{7,8,TILE_WALL},{8,8,TILE_DOOR},
    {3,10,TILE_TRAP},{3,11,TILE_DIAMOND},{7,12,TILE_COIN},{5,13,TILE_TRAP},{9,14,TILE_DIAMOND},
    {10,10,TILE_TRAP},{11,15,TILE_TRAP},{12,16,TILE_EXIT}
};
static const placement_t level3[] = {
    {2,2,TILE_DIAMOND},{5,2,TILE_COIN},{11,2,TILE_KEY},{8,3,TILE_WALL},{9,3,TILE_WALL},
    {3,4,TILE_WALL},{4,4,TILE_WALL},{7,4,TILE_TRAP},{10,5,TILE_DIAMOND},{11,5,TILE_COIN},
    {5,7,TILE_COIN},{6,7,TILE_WALL},{7,7,TILE_WALL},{8,7,TILE_WALL},{9,7,TILE_WALL},{10,8,TILE_DOOR},
    {3,9,TILE_DIAMOND},{4,10,TILE_TRAP},{8,11,TILE_COIN},{2,12,TILE_TRAP},{10,12,TILE_DIAMOND},
    {4,14,TILE_WALL},{5,14,TILE_WALL},{6,14,TILE_WALL},{9,14,TILE_TRAP},{11,15,TILE_TRAP},{12,16,TILE_EXIT}
};
static const level_def_t defs[] = {
    {1,1,12,3,level1,sizeof(level1)/sizeof(level1[0])},
    {1,1,12,3,level2,sizeof(level2)/sizeof(level2[0])},
    {1,1,12,3,level3,sizeof(level3)/sizeof(level3[0])}
};

void levels_load(uint8_t level, uint8_t map[MAP_ROWS][MAP_COLUMNS], uint8_t *px, uint8_t *py, uint8_t *ex, uint8_t *ey) {
    const level_def_t *d = &defs[level < 3 ? level : 2];
    for (uint8_t y=0; y<MAP_ROWS; ++y)
        for (uint8_t x=0; x<MAP_COLUMNS; ++x)
            map[y][x] = (x==0 || y==0 || x==MAP_COLUMNS-1 || y==MAP_ROWS-1) ? TILE_WALL : TILE_FLOOR;
    for (uint8_t i=0; i<d->count; ++i) map[d->items[i].y][d->items[i].x] = d->items[i].tile;
    *px=d->px; *py=d->py; *ex=d->ex; *ey=d->ey;
}
