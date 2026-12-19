#include "map.h"
#include "utils.h"
#include "stats.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    UPDATE_CONTINUE = 0,
    UPDATE_EMERGENCY,
    UPDATE_EXIT,
    UPDATE_NEXT_FLOOR
} UpdateResult;

typedef struct {
    int resources_collected;
    int monsters_defeated;
    int next_floor_medkit_bonus;
    char last_event[256];
} AdventureState;

static int inside_map(int x, int y, int width, int height) {
    return x >= 0 && x < width && y >= 0 && y < height;
}

static void free_grid(char **grid, int height) {
    if (grid == NULL) {
        return;
    }

    for (int y = 0; y < height; y++) {
        free(grid[y]);
    }

    free(grid);
}

static void free_map(GameMap *map) {
    if (map == NULL) {
        return;
    }

    free_grid(map->grid, map->height);
    free(map->entities);
    free(map);
}

static int scaled_value(int base, int depth) {
    double value = (double)base;

    for (int i = 1; i < depth; i++) {
        value *= FLOOR_SCALING_FACTOR;
    }

    return (int)(value + 0.5);
}

static char symbol_for_entity(EntityType type) {
    switch (type) {
        case ENTITY_ROCK:    return 'B';
        case ENTITY_BUSH:    return 'S';
        case ENTITY_PIT:     return 'H';
        case ENTITY_MEDKIT:  return '+';
        case ENTITY_MONSTER: return 'M';
        case ENTITY_ENT:     return 'E';
        case ENTITY_CRYSTAL: return 'C';
        default:             return '?';
    }
}

static int add_entity(GameMap *map, Entity entity) {
    if (map == NULL || map->entities == NULL ||
        map->entity_count >= map->entity_capacity) {
        return 0;
    }

    map->entities[map->entity_count++] = entity;

    if (entity.type == ENTITY_ROCK || entity.type == ENTITY_BUSH) {
        map->resources_initial++;
    }

    return 1;
}

static Entity *find_entity(GameMap *map, int x, int y) {
    if (map == NULL) {
        return NULL;
    }

    for (int i = 0; i < map->entity_count; i++) {
        Entity *entity = &map->entities[i];

        if (entity->alive && entity->x == x && entity->y == y) {
            return entity;
        }
    }

    return NULL;
}

static int position_is_free(GameMap *map, int x, int y) {
    if (!inside_map(x, y, map->width, map->height)) {
        return 0;
    }

    if (map->grid[y][x] != '.') {
        return 0;
    }

    return find_entity(map, x, y) == NULL;
}

static int place_entity_randomly(GameMap *map, EntityType type, int depth) {
    if (map == NULL) {
        return 0;
    }

    int attempts = map->width * map->height * 2;

    for (int i = 0; i < attempts; i++) {
        int x = 1 + rand() % (map->width - 2);
        int y = 1 + rand() % (map->height - 2);

        if (!position_is_free(map, x, y)) {
            continue;
        }

        Entity entity = {0};
        entity.type = type;
        entity.x = x;
        entity.y = y;
        entity.alive = 1;

        switch (type) {
            case ENTITY_ROCK:
                entity.hp = scaled_value(RESOURCE_HP_BASE, depth);
                entity.drop_item_id = ITEM_STONE;
                break;

            case ENTITY_BUSH:
                entity.hp = scaled_value(RESOURCE_HP_BASE, depth);
                entity.drop_item_id = ITEM_WOOD;
                break;

            case ENTITY_PIT:
            case ENTITY_MEDKIT:
                entity.hp = 1;
                break;

            case ENTITY_MONSTER:
            case ENTITY_ENT:
                entity.hp = scaled_value(MONSTER_HP_BASE, depth);
                entity.attack = scaled_value(MONSTER_ATTACK_BASE, depth);
                entity.defense = scaled_value(MONSTER_DEFENSE_BASE, depth);
                break;

            case ENTITY_CRYSTAL:
                entity.hp = scaled_value(RESOURCE_HP_BASE, depth);
                entity.drop_item_id = ITEM_EMPTY;
                break;
        }

        entity.max_hp = entity.hp;
        return add_entity(map, entity);
    }

    return 0;
}

static GameMap *generate_floor(int depth,  int medkit_bonus) {
    GameMap *map = malloc(sizeof(*map));
    if (map == NULL) {
        return NULL;
    }

    memset(map,  0,  sizeof(*map));

    map->width = MIN_MAP_SIZE + rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);
    map->height = MIN_MAP_SIZE + rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);
    map->floors_completed = depth;
    map->entity_capacity = map->width * map->height;

    map->grid = malloc((size_t)map->height * sizeof(*map->grid));
    map->entities = calloc((size_t)map->entity_capacity,  sizeof(*map->entities));

    if (map->grid == NULL || map->entities == NULL) {
        free(map->grid);
        free(map->entities);
        free(map);
        return NULL;
    }

    for (int y = 0; y < map->height; y++) {
        map->grid[y] = malloc((size_t)map->width * sizeof(**map->grid));

        if (map->grid[y] == NULL) {
            for (int row = 0; row < y; row++) {
                free(map->grid[row]);
            }

            free(map->grid);
            free(map->entities);
            free(map);
            return NULL;
        }
    }

    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            if (x == 0 || y == 0 ||
                x == map->width - 1 || y == map->height - 1) {
                map->grid[y][x] = '#';
            } else {
                map->grid[y][x] = '.';
            }
        }
    }

    player->x = 1 + rand() % (map->width - 2);
    player->y = 1 + rand() % (map->height - 2);

    
    int up_x;
    int up_y;

    do {
        up_x = 1 + rand() % (map->width - 2);
        up_y = 1 + rand() % (map->height - 2);
    } while (up_x == player->x && up_y == player->y);

    map->grid[up_y][up_x] = 'U';

    int down_x;
    int down_y;

    do {
        down_x = 1 + rand() % (map->width - 2);
        down_y = 1 + rand() % (map->height - 2);
    } while ((down_x == player->x && down_y == player->y) ||
             (down_x == up_x && down_y == up_y));

    map->grid[down_y][down_x] = 'D';

    int interior = (map->width - 2) * (map->height - 2);
    int object_count = interior / 8;

    if (object_count < 4) {
        object_count = 4;
    }

    for (int i = 0; i < object_count; i++) {
        int roll = rand() % 100;
        EntityType type;

        if (roll < 22) {
            type = ENTITY_ROCK;
        } else if (roll < 42) {
            type = ENTITY_BUSH;
        } else if (roll < 50) {
            type = ENTITY_PIT;
        } else if (roll < 58) {
            type = ENTITY_MEDKIT;
        } else if (roll < 66) {
            type = ENTITY_CRYSTAL;
        } else {
            type = ENTITY_MONSTER;
        }

        place_entity_randomly(map,  type,  depth);
    }

    if (medkit_bonus) {
        int extra_medkits = object_count / 10;

        if (extra_medkits < 1) {
            extra_medkits = 1;
        }

        for (int i = 0; i < extra_medkits; i++) {
            place_entity_randomly(map,  ENTITY_MEDKIT,  depth);
        }
    }

    stats_record_floor_enter(depth);
    return map;
}

// INPUT

static char input_phase(void) {
    char input[32];

    printf("Команда (W/A/S/D/Q): ");
    read_line(input, sizeof(input));

    char command = input[0];

    if (command >= 'a' && command <= 'z') {
        command = (char)(command - 'a' + 'A');
    }

    return command;
}

// UPDATE

static int stamina_cost(int base_cost) {
    int cost = base_cost;

    if (global_weather.type == WEATHER_RAIN) {
        cost *= 2;
    }

    if (global_weather.temperature < 5 && !player_has_jacket()) {
        cost = (cost * 7 + 3) / 4;
    }

    return cost;
}

static void spend_stamina(int amount) {
    player->stamina -= amount;

    if (player->stamina < 0) {
        player->stamina = 0;
    }
}

static void set_event(AdventureState *state, const char *message) {
    snprintf(state->last_event, sizeof(state->last_event), "%s", message);
}

static int add_item_to_inventory(AdventureState *state, int item_id) {
    if (inventory_add_item(item_id)) {
        state->resources_collected++;
        return 1;
    }

    printf("Рюкзак полон!\n");
    set_event(state, "Рюкзак полон!");
    return 0;
}

static void give_bush_drops(AdventureState *state) {
    add_item_to_inventory(state, ITEM_WOOD);

    int stick_roll = rand() % 100;
    int stick_count =
        stick_roll < 15 ? 1 :
        stick_roll < 60 ? 2 : 3;

    for (int i = 0; i < stick_count; i++) {
        add_item_to_inventory(state, ITEM_STICK);
    }

    int food_item = (rand() % 2 == 0) ? ITEM_APPLE : ITEM_BERRY;
    add_item_to_inventory(state, food_item);

    int egg_count = (rand() % 100 < 40) ? 1 : 2;

    for (int i = 0; i < egg_count; i++) {
        add_item_to_inventory(state, ITEM_EGG);
    }

    snprintf(state->last_event, sizeof(state->last_event),
             "Куст срублен: собраны предметы. Последний предмет: %s.",
             item_names[food_item]);
}

static void remove_entity(GameMap *map, Entity *entity) {
    (void)map;

    if (entity != NULL) {
        entity->alive = 0;
    }
}

static void maybe_spawn_ents(GameMap *map) {
    if (map->nature_revenge_triggered ||
        map->resources_initial <= 0 ||
        map->resources_destroyed * 2 <= map->resources_initial) {
        return;
    }

    map->nature_revenge_triggered = 1;

    int spawned = 0;

    for (int i = 0; i < 3; i++) {
        if (place_entity_randomly(map, ENTITY_ENT, map->floors_completed)) {
            spawned++;
        }
    }

    printf("Гнев природы! Появились Энты: %d.\n", spawned);
    stats_record_nature_wrath();
}

static int calculate_damage(int attack, int defense) {
    int damage = attack - defense / 2;
    return damage < 1 ? 1 : damage;
}

static int interact_with_entity(
    GameMap *map,
    Entity *entity,
    AdventureState *state
) {
    if (entity == NULL || !entity->alive) {
        set_event(state, "На клетке нет живой сущности.");
        return 0;
    }

    if (entity->type == ENTITY_CRYSTAL) {
        spend_stamina(stamina_cost(2));
        set_event(state, "Этот кристалл пока что разбить невозможно");
        return player->stamina <= 0;
    }

    if (entity->type == ENTITY_ROCK || entity->type == ENTITY_BUSH) {
        spend_stamina(stamina_cost(2));

        int dealt = player_attack_value();
        entity->hp -= dealt;

        if (entity->hp > 0) {
            snprintf(state->last_event, sizeof(state->last_event),
                     "Нанесено %d урона ресурсу; прочность %d/%d.",
                     dealt, entity->hp, entity->max_hp);
        } else {
            EntityType defeated_type = entity->type;
            int drop_id = entity->drop_item_id;

            remove_entity(map, entity);
            map->resources_destroyed++;

            if (defeated_type == ENTITY_BUSH) {
                give_bush_drops(state);
                map->nature_revenge_triggered =
                    map->nature_revenge_triggered;
            } else if (drop_id > ITEM_EMPTY && drop_id < MAX_ITEMS) {
                if (add_item_to_inventory(state, drop_id)) {
                    snprintf(state->last_event, sizeof(state->last_event),
                             "Валун разбит: получено %s.",
                             item_names[drop_id]);
                }
            }

            maybe_spawn_ents(map);
        }

        return player->stamina <= 0;
    }

    if (entity->type == ENTITY_MONSTER || entity->type == ENTITY_ENT) {
        spend_stamina(stamina_cost(2));

        int hero_damage =
            calculate_damage(player_attack_value(), entity->defense);
        entity->hp -= hero_damage;
        stats_record_damage_dealt(hero_damage);

        if (inventory_has_item(ITEM_MACE) && player->mace_durability > 0) {
            player->mace_durability--;

            if (player->mace_durability <= 0) {
                inventory_remove_item(ITEM_MACE);
                set_event(state, "Булава сломалась.");
            }
        }

        if (entity->hp <= 0) {
            int reward = BASE_REWARD_MULTIPLIER * map->floors_completed;
            EntityType defeated_type = entity->type;

            player->gold += reward;
            state->monsters_defeated++;

            remove_entity(map, entity);

            if (rand() % 100 < 50) {
                int loot = (rand() % 2 == 0) ? ITEM_MUSHROOM : ITEM_CLOTH;
                add_item_to_inventory(state, loot);
            }
            stats_record_monster_kill(entity->type == ENTITY_ENT);
            snprintf(state->last_event, sizeof(state->last_event),
                     "Противник побеждён: +%d золота.", reward);

            if (defeated_type == ENTITY_MONSTER) {
                map->nature_anger++;
                maybe_spawn_ents(map);
            }

            return player->stamina <= 0;
        }

        int monster_damage =
            calculate_damage(entity->attack, player->defense);
        player->health -= monster_damage;
        stats_record_damage_received(monster_damage);

        snprintf(state->last_event, sizeof(state->last_event),
                 "Вы нанесли %d урона и получили %d урона.",
                 hero_damage, monster_damage);

        if (player->health <= 0) {
            player->health = 0;
            return 1;
        }

        return player->stamina <= 0;
    }

    if (entity->type == ENTITY_MEDKIT) {
        player->x = entity->x;
        player->y = entity->y;

        player->health += 20;
        player->stamina += 15;

        if (player->health > player->max_health) {
            player->health = player->max_health;
        }
        if (player->stamina > player->max_stamina) {
            player->stamina = player->max_stamina;
        }

        remove_entity(map, entity);
        stats_record_medkit();
        stats_record_step();
        set_event(state, "Подобрана аптечка: восстановлены здоровье и силы.");
        return 0;
    }

    if (entity->type == ENTITY_PIT) {
        player->x = entity->x;
        player->y = entity->y;
        stats_record_pit();
        stats_record_step();
        spend_stamina(stamina_cost(10));
        set_event(state, "Вы вошли в яму и потеряли 10 ед. выносливости.");
        return player->stamina <= 0;
    }

    return 0;
}

static UpdateResult update_phase(
    GameMap **map_ptr,
    char command,
    AdventureState *state
) {
    GameMap *map = *map_ptr;

    if (command == 'Q') {
        if (map->grid[player->y][player->x] == 'U') {
            return UPDATE_EXIT;
        }

        set_event(state, "Чтобы уйти домой, нужно встать на лестницу U.");
        return UPDATE_CONTINUE;
    }

    int new_x = player->x;
    int new_y = player->y;

    switch (command) {
        case 'W': new_y--; break;
        case 'A': new_x--; break;
        case 'S': new_y++; break;
        case 'D': new_x++; break;
        default:
            set_event(state, "Неверная команда.");
            return UPDATE_CONTINUE;
    }

    if (!inside_map(new_x, new_y, map->width, map->height) ||
        map->grid[new_y][new_x] == '#') {
        stats_record_wall_attempt();
        set_event(state, "Стена или край карты.");
        return UPDATE_CONTINUE;
    }

    Entity *entity = find_entity(map, new_x, new_y);

    if (entity != NULL) {
        int emergency = interact_with_entity(map, entity, state);

        return emergency ? UPDATE_EMERGENCY : UPDATE_CONTINUE;
    }

    char tile = map->grid[new_y][new_x];

    if (tile == 'D') {
        int gentle_floor =
            map->resources_initial > 0 &&
            map->resources_destroyed * 10 < map->resources_initial;

        state->next_floor_medkit_bonus = gentle_floor;

        int reward = BASE_REWARD_MULTIPLIER * map->floors_completed;
        player->gold += reward;

        stats_record_step();
        stats_record_floor_complete();
        spend_stamina(stamina_cost(1));
        update_time(1);

        snprintf(state->last_event, sizeof(state->last_event),
                 "Переход на следующий этаж; найдено %d золота.", reward);

        if (player->stamina <= 0) {
            return UPDATE_EMERGENCY;
        }

        return UPDATE_NEXT_FLOOR;
    }

    player->x = new_x;
    player->y = new_y;
    stats_record_step();
    spend_stamina(stamina_cost(1));

    if (player->stamina <= 0) {
        set_event(state, "Вы выбились из сил.");
        return UPDATE_EMERGENCY;
    }

    set_event(state, tile == 'U'
        ? "Вы поднялись к лестнице выхода."
        : "Вы переместились.");

    return UPDATE_CONTINUE;
}

// RENDER

static void render_phase(const GameMap *map, const AdventureState *state) {

    printf("Этаж глубины: %d\n", map->floors_completed);

    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            int dx = x - player->x;
            int dy = y - player->y;

            int vision = global_weather.type == WEATHER_FOG
                ? 2
                : VISION_RADIUS;

            if (dx * dx + dy * dy > vision * vision) {
                putchar('?');
                continue;
            }

            if (x == player->x && y == player->y) {
                putchar('@');
                continue;
            }

            Entity *entity = find_entity((GameMap *)map, x, y);

            if (entity != NULL) {
                putchar(symbol_for_entity(entity->type));
            } else {
                putchar(map->grid[y][x]);
            }
        }

        putchar('\n');
    }

    print_hud_status(
        player->name,
        player->health,
        player->max_health,
        player->stamina,
        player->max_stamina,
        player->gold,
        map->floors_completed,
        current_day,
        current_hour
    );

    printf("Последнее событие: %s\n", state->last_event);
    printf("Обозначения: @ герой, B валун, S куст, H яма, + аптечка, "
           "M монстр, E Энт, C кристалл, U/D лестницы.\n");
}

void end_adventure(GameMap *map, int emergency) {
    free_map(map);

    if (!emergency) {
        printf("\nВы успешно вернулись домой.\n");
        return;
    }

    if (player != NULL) {
        player->gold /= 2;
        sleep_until_morning();
        player->health = player->max_health;
        player->stamina = player->max_stamina;
    }
    stats_record_home_return();
    printf("\n*** ОБМОРОК ***\n");
    printf("Вы упали без сил! Спасатели забрали половину золота.\n");
}

void start_adventure(void) {
    if (player == NULL) {
        printf("Сначала создайте персонажа!\n");
        return;
    }

    if (player->stamina <= 0) {
        printf("Вы слишком устали. Отдохните.\n");
        return;
    }

    if (current_hour >= 2 && current_hour < 8) {
        printf("Сейчас ночь (02:00–08:00). Отправиться можно утром.\n");
        return;
    }

    AdventureState state = {0};
    state.next_floor_medkit_bonus = 0;
    snprintf(state.last_event, sizeof(state.last_event), "Поход начался.");

    GameMap *map = generate_floor(1, 0);
    if (map == NULL) {
        printf("Ошибка генерации карты.\n");
        return;
    }
    
    render_phase(map, &state);

    int emergency = 0;
    int finished = 0;

    while (!finished) {
        if (player->health <= 0 || player->stamina <= 0 ||
            (current_hour >= 2 && current_hour < 8)) {
            emergency = 1;
            break;
        }

        char command = input_phase();

        UpdateResult result = update_phase(&map, command, &state);

        if (result == UPDATE_NEXT_FLOOR) {
            int next_depth = map->floors_completed + 1;
            int medkit_bonus = state.next_floor_medkit_bonus;

            free_map(map);
            map = generate_floor(next_depth, medkit_bonus);

            if (map == NULL) {
                printf("Не удалось создать следующий этаж.\n");
                finished = 1;
                break;
            }
        } else if (result == UPDATE_EXIT) {
            finished = 1;
        } else if (result == UPDATE_EMERGENCY) {
            emergency = 1;
            finished = 1;
        }

        if (!finished) {
            render_phase(map, &state);
        }
    }

    append_adventure_diary(
        current_day,
        map != NULL ? map->floors_completed : 1,
        state.resources_collected,
        state.monsters_defeated,
        emergency
    );

    free_map(map);

    if (emergency) {
        printf("\n*** ОБМОРОК ***\n");
        printf("Вы упали без сил! Спасатели забрали половину золота.\n");

        player->gold /= 2;
        sleep_until_morning();
        player->health = player->max_health;
        player->stamina = player->max_stamina;

        printf("Вы проснулись дома.\n");
    } else {
        printf("\nВы успешно вернулись домой.\n");
    }
}
