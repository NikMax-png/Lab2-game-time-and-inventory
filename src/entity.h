#ifndef ENTITY_H
#define ENTITY_H

typedef enum {
    ENTITY_ROCK,
    ENTITY_BUSH,
    ENTITY_PIT,
    ENTITY_MEDKIT,
    ENTITY_MONSTER,
    ENTITY_ENT,
    ENTITY_CRYSTAL
} EntityType;

typedef struct Entity {
    EntityType type;
    int x;
    int y;
    int hp;
    int max_hp;
    int attack;
    int defense;
    int drop_item_id;
    int alive;
} Entity;

#endif
