#ifndef ENTITY_H
#define ENTITY_H

#include "game.h"

typedef enum {
    ENT_TREE = 0,
    ENT_ROCK,
    ENT_HEAL,
    ENT_MONSTER,
    ENT_ENT
} EntityType;

typedef struct Entity {
    EntityType type;
    char symbol;
    int x;
    int y;
    int hp;
    int max_hp;
    int attack;
    int defense;
    int drop_item_id;
    int reward_gold;
    int is_alive;
} Entity;

typedef enum {
    ENTITY_ACTION_FAILED = 0,
    ENTITY_ACTION_DONE = 1,
    ENTITY_PLAYER_DOWN = -1
} EntityActionResult;

int generate_entities(Map *map, int healing_bonus);
void free_entities(Map *map);
Entity *find_entity(Map *map, int x, int y);
EntityActionResult interact_entity(GameState *game, Entity *entity);

#endif
