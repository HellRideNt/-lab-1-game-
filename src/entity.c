#include "entity.h"

#include <stdio.h>
#include <stdlib.h>

#define FLOOR_CELL '.'
#define TREE_SYMBOL 'T'
#define ROCK_SYMBOL 'R'
#define HEAL_SYMBOL '+'
#define MONSTER_SYMBOL 'M'
#define MIN_ENTITY_COUNT 6
#define MAX_ENTITY_COUNT 20
#define ENTITY_CELLS_DIVISOR 30
#define HEALING_BUSH_DIVISOR 5
#define DEPTH_GROWTH_PERCENT 15
#define PERCENT_TOTAL 100
#define ACTION_STAMINA_COST 2
#define HEAL_AMOUNT 25
#define MIN_DAMAGE 1
#define TROPHY_CHANCE 25

static int random_range(int min, int max) {
    return min + rand() % (max - min + 1);
}

static int scaled_value(int base, int floor) {
    int multiplier = PERCENT_TOTAL + (floor - 1) * DEPTH_GROWTH_PERCENT;
    return base * multiplier / PERCENT_TOTAL;
}

static int find_free_cell(Map *map, int *out_x, int *out_y) {
    int count = 0;
    int target;

    for (int y = 1; y < map->height - 1; y++) {
        for (int x = 1; x < map->width - 1; x++) {
            if (map->cells[y][x] == FLOOR_CELL) count++;
        }
    }
    if (count == 0) return 0;

    target = rand() % count;
    for (int y = 1; y < map->height - 1; y++) {
        for (int x = 1; x < map->width - 1; x++) {
            if (map->cells[y][x] != FLOOR_CELL) continue;
            if (target-- == 0) {
                *out_x = x;
                *out_y = y;
                return 1;
            }
        }
    }
    return 0;
}

static void set_entity(Entity *entity, EntityType type, int floor) {
    entity->type = type;
    entity->is_alive = 1;
    entity->drop_item_id = 0;

    switch (type) {
        case ENT_TREE:
            entity->symbol = TREE_SYMBOL;
            entity->max_hp = scaled_value(10, floor);
            entity->drop_item_id = 1;
            break;
        case ENT_ROCK:
            entity->symbol = ROCK_SYMBOL;
            entity->max_hp = scaled_value(15, floor);
            entity->drop_item_id = 2;
            break;
        case ENT_HEAL:
            entity->symbol = HEAL_SYMBOL;
            entity->max_hp = 1;
            break;
        case ENT_MONSTER:
            entity->symbol = MONSTER_SYMBOL;
            entity->max_hp = scaled_value(25, floor);
            entity->attack = scaled_value(8, floor);
            entity->defense = scaled_value(2, floor);
            entity->reward_gold = scaled_value(20, floor);
            break;
        case ENT_ENT:
            entity->symbol = 'E';
            entity->max_hp = scaled_value(45, floor);
            entity->attack = scaled_value(12, floor);
            entity->defense = scaled_value(7, floor);
            entity->reward_gold = scaled_value(45, floor);
            break;
    }
    entity->hp = entity->max_hp;
}

int generate_entities(Map *map, int healing_bonus) {
    int area = (map->width - 2) * (map->height - 2);
    int count = area / ENTITY_CELLS_DIVISOR;
    int heal_count;

    if (count < MIN_ENTITY_COUNT) count = MIN_ENTITY_COUNT;
    if (count > MAX_ENTITY_COUNT) count = MAX_ENTITY_COUNT;
    map->entity_capacity = area;
    map->entities = calloc((size_t)map->entity_capacity, sizeof(Entity));
    if (map->entities == NULL) return 0;

    heal_count = count / HEALING_BUSH_DIVISOR;
    if (heal_count == 0) heal_count = 1;
    if (healing_bonus) heal_count *= 2;
    map->healing_bonus = healing_bonus;

    for (int i = 0; i < count; i++) {
        EntityType type;
        int x, y;

        if (i < heal_count) {
            type = ENT_HEAL;
        } else {
            switch (random_range(0, 3)) {
                case 0: type = ENT_TREE; break;
                case 1: type = ENT_ROCK; break;
                default: type = ENT_MONSTER; break;
            }
        }

        if (!find_free_cell(map, &x, &y)) break;
        Entity *entity = &map->entities[map->entity_count++];
        set_entity(entity, type, map->floor);
        entity->x = x;
        entity->y = y;
        map->cells[y][x] = entity->symbol;
        if (type == ENT_TREE || type == ENT_ROCK) map->resource_count++;
    }

    return 1;
}

void free_entities(Map *map) {
    if (map == NULL || map->entities == NULL) return;
    printf("Память массива сущностей по адресу %p освобождена\n",
           (void *)map->entities);
    free(map->entities);
    map->entities = NULL;
    map->entity_count = 0;
    map->entity_capacity = 0;
}

Entity *find_entity(Map *map, int x, int y) {
    if (map == NULL) return NULL;
    for (int i = 0; i < map->entity_count; i++) {
        Entity *entity = &map->entities[i];
        if (entity->is_alive && entity->x == x && entity->y == y) {
            return entity;
        }
    }
    return NULL;
}

static int add_drop(Player *player, int item_id) {
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (player->inventory[i] == 0) {
            player->inventory[i] = item_id;
            return 1;
        }
    }
    return 0;
}

static void remove_entity(Map *map, Entity *entity) {
    map->cells[entity->y][entity->x] = FLOOR_CELL;
    entity->is_alive = 0;
}

static int spawn_ent(Map *map) {
    int x, y;
    if (map->entity_count >= map->entity_capacity ||
        !find_free_cell(map, &x, &y)) {
        return 0;
    }

    Entity *ent = &map->entities[map->entity_count++];
    set_entity(ent, ENT_ENT, map->floor);
    ent->x = x;
    ent->y = y;
    map->cells[y][x] = ent->symbol;
    map->ents_spawned++;
    return 1;
}

static void check_nature_balance(Map *map) {
    char previous_event[LAST_EVENT_SIZE];

    if (map->ents_spawned > 0 || map->resource_count == 0) return;
    if (map->resources_destroyed * PERCENT_TOTAL <= map->resource_count * 50) return;

    int spawned = spawn_ent(map);
    spawned += spawn_ent(map);
    if (spawned > 0) {
        snprintf(previous_event, sizeof(previous_event), "%s", map->last_event);
        snprintf(map->last_event, sizeof(map->last_event),
                 "%.80s Гнев природы: появились Энты (%d).",
                 previous_event, spawned);
    }
}

EntityActionResult interact_entity(GameState *game, Entity *entity) {
    Player *player = game->player;
    Map *map = game->map;

    if (player->stamina < ACTION_STAMINA_COST) {
        player->stamina = 0;
        snprintf(map->last_event, sizeof(map->last_event),
                 "Не хватило выносливости на действие.");
        return ENTITY_PLAYER_DOWN;
    }
    player->stamina -= ACTION_STAMINA_COST;

    if (entity->type == ENT_TREE || entity->type == ENT_ROCK) {
        entity->hp -= player->attack;
        if (entity->hp > 0) {
            snprintf(map->last_event, sizeof(map->last_event),
                     "Удар: -%d прочности, осталось %d.",
                     player->attack, entity->hp);
            return ENTITY_ACTION_DONE;
        }

        remove_entity(map, entity);
        map->resources_destroyed++;
        if (entity->type == ENT_TREE) map->nature_anger++;
        if (add_drop(player, entity->drop_item_id)) {
            snprintf(map->last_event, sizeof(map->last_event),
                     "Добыто: %s.", game->item_names[entity->drop_item_id]);
        } else {
            snprintf(map->last_event, sizeof(map->last_event),
                     "Ресурс добыт, но рюкзак полон.");
        }
        check_nature_balance(map);
        return ENTITY_ACTION_DONE;
    }

    if (entity->type == ENT_HEAL) {
        int old_hp = player->hp;
        int old_stamina = player->stamina;
        player->hp += HEAL_AMOUNT;
        player->stamina += HEAL_AMOUNT;
        if (player->hp > player->max_hp) player->hp = player->max_hp;
        if (player->stamina > player->max_stamina) {
            player->stamina = player->max_stamina;
        }
        player->x = entity->x;
        player->y = entity->y;
        remove_entity(map, entity);
        snprintf(map->last_event, sizeof(map->last_event),
                 "Куст восстановил %d HP и %d выносливости.",
                 player->hp - old_hp, player->stamina - old_stamina);
        return ENTITY_ACTION_DONE;
    }

    int player_damage = player->attack - entity->defense / 2;
    if (player_damage < MIN_DAMAGE) player_damage = MIN_DAMAGE;
    entity->hp -= player_damage;
    if (entity->hp <= 0) {
        int reward = entity->reward_gold;
        remove_entity(map, entity);
        player->gold += reward;
        map->monsters_defeated++;
        map->nature_anger++;
        if (rand() % PERCENT_TOTAL < TROPHY_CHANCE) {
            if (add_drop(player, 4)) {
                snprintf(map->last_event, sizeof(map->last_event),
                         "Противник побеждён: +%d золота, трофей %s.",
                         reward, game->item_names[4]);
            } else {
                snprintf(map->last_event, sizeof(map->last_event),
                         "Противник побеждён: +%d золота. Рюкзак полон.",
                         reward);
            }
        } else {
            snprintf(map->last_event, sizeof(map->last_event),
                     "Противник побеждён: +%d золота.", reward);
        }
        return ENTITY_ACTION_DONE;
    }

    int enemy_damage = entity->attack - player->defense / 2;
    if (enemy_damage < MIN_DAMAGE) enemy_damage = MIN_DAMAGE;
    player->hp -= enemy_damage;
    snprintf(map->last_event, sizeof(map->last_event),
             "Вы нанесли %d урона; противник ответил на %d. У него %d HP.",
             player_damage, enemy_damage, entity->hp);
    if (player->hp <= 0) return ENTITY_PLAYER_DOWN;

    return ENTITY_ACTION_DONE;
}
