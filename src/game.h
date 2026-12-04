#ifndef GAME_H
#define GAME_H

#define PLAYER_NAME_SIZE 32
#define ITEM_NAME_SIZE 32
#define ITEMS_COUNT 10
#define INVENTORY_SIZE 10
#define NIGHT_HOUR 2
#define MORNING_HOUR 8
#define LAST_EVENT_SIZE 160

struct Entity;

typedef enum {
    HOUSE_TENT = 0,
    HOUSE_CABIN,
    HOUSE_HOME,
    HOUSE_MANSION
} HouseLevel;

typedef enum {
    DIR_NONE = 0,
    DIR_UP,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT,
    DIR_QUIT
} Direction;

typedef struct {
    HouseLevel level;
    int upgrade_cost;
    int comfort;
} Farmhouse;

typedef struct Player {
    char name[PLAYER_NAME_SIZE];

    int hp;
    int max_hp;
    int stamina;
    int max_stamina;
    int gold;
    int attack;
    int defense;

    int x;
    int y;

    int inventory[INVENTORY_SIZE];
    Farmhouse farmhouse;
} Player;

typedef struct Map {
    char **cells;
    int width;
    int height;
    int floor;
    struct Entity *entities;
    int entity_count;
    int entity_capacity;
    int resource_count;
    int resources_destroyed;
    int nature_anger;
    int ents_spawned;
    int monsters_defeated;
    int healing_bonus;
    char last_event[LAST_EVENT_SIZE];
} Map;

typedef struct {
    Player *player;
    Map *map;

    int day;
    int hour;
    int trip_resources;
    int trip_monsters;
    int trip_floor;

    char item_names[ITEMS_COUNT][ITEM_NAME_SIZE];
} GameState;

#endif
