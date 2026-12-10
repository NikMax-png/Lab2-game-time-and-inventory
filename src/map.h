#ifndef MAP_H
#define MAP_H

#include "player.h"
#include "entity.h"

#define MIN_MAP_SIZE 5
#define MAX_MAP_SIZE 30
#define VISION_RADIUS 4
#define BASE_REWARD_MULTIPLIER 10
#define RESOURCE_HP_BASE 20
#define MONSTER_HP_BASE 20
#define MONSTER_ATTACK_BASE 4
#define MONSTER_DEFENSE_BASE 2
#define FLOOR_SCALING_FACTOR 1.35

typedef struct {
    char **grid;
    int width;
    int height;
    int floors_completed;

    Entity *entities;
    int entity_count;
    int entity_capacity;

    int resources_initial;
    int resources_destroyed;
    int nature_anger;
    int nature_revenge_triggered;
} GameMap;

void start_adventure(void);
void end_adventure(GameMap *map, int emergency);

#endif
