#include "map.h"
#include "utils.h"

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
    double result = (double)base;

    for (int i = 1; i < depth; i++) {
        result *= FLOOR_SCALING_FACTOR;
    }

    return (int)(result + 0.5);
}

static char entity_symbol(EntityType type) {
    switch (type) {
        case ENTITY_ROCK: return 'B';
        case ENTITY_BUSH: return 'S';
        case ENTITY_PIT: return 'H';
        case ENTITY_MEDKIT: return '+';
        case ENTITY_MONSTER: return 'M';
        case ENTITY_ENT: return 'E';
        case ENTITY_CRYSTAL: return 'C';
        default: return '.';
    }
}

static int add_entity(GameMap *map, Entity entity) {
    if (map == NULL || map->entity_count >= map->entity_capacity) {
        return 0;
    }

    map->entities[map->entity_count] = entity;
    map->entity_count++;

    map->grid[entity.y][entity.x] = entity_symbol(entity.type);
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

static int place_entity_randomly(GameMap *map,  EntityType type,  int depth) {
    if (map == NULL) {
        return 0;
    }

    for (int attempts = 0; attempts < map->width * map->height * 2; attempts++) {
        int x = 1 + rand() % (map->width - 2);
        int y = 1 + rand() % (map->height - 2);

        if (map->grid[y][x] != '.') {
            continue;
        }

        Entity entity = {0};
        entity.type = type;
        entity.x = x;
        entity.y = y;
        entity.alive = 1;

        if (type == ENTITY_ROCK) {
            entity.hp = scaled_value(RESOURCE_HP_BASE,  depth);
            entity.drop_item_id = ITEM_STONE;
        } else if (type == ENTITY_BUSH) {
            entity.hp = scaled_value(RESOURCE_HP_BASE,  depth);
            entity.drop_item_id = ITEM_WOOD;
        } else if (type == ENTITY_PIT) {
            entity.hp = 1;
        } else if (type == ENTITY_MEDKIT) {
            entity.hp = 1;
        } else if (type == ENTITY_MONSTER || type == ENTITY_ENT) {
            entity.hp = scaled_value(MONSTER_HP_BASE,  depth);
            entity.attack = scaled_value(MONSTER_ATTACK_BASE,  depth);
            entity.defense = scaled_value(MONSTER_DEFENSE_BASE,  depth);
        } else if (type == ENTITY_CRYSTAL) {
            entity.hp = scaled_value(RESOURCE_HP_BASE,  depth);
            entity.drop_item_id = ITEM_EMPTY;
        }

        entity.max_hp = entity.hp;

        if (!add_entity(map,  entity)) {
            return 0;
        }

        if (type == ENTITY_ROCK || type == ENTITY_BUSH) {
            map->resources_initial++;
        }

        return 1;
    }

    return 0;
}

static GameMap *generate_floor(int depth, int medkit_multiplier) {
    GameMap *map = malloc(sizeof(GameMap));
    if (map == NULL) {
        return NULL;
    }

    map->width = MIN_MAP_SIZE + rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);
    map->height = MIN_MAP_SIZE + rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);
    map->floors_completed = depth;
    map->entity_capacity = map->width * map->height;
    map->entity_count = 0;
    map->resources_initial = 0;
    map->resources_destroyed = 0;
    map->nature_revenge_triggered = 0;

    map->grid = malloc((size_t)map->height * sizeof(char *));
    map->entities = malloc((size_t)map->entity_capacity * sizeof(Entity));

    if (map->grid == NULL || map->entities == NULL) {
        free(map->grid);
        free(map->entities);
        free(map);
        return NULL;
    }

    for (int y = 0; y < map->height; y++) {
        map->grid[y] = malloc((size_t)map->width * sizeof(char));

        if (map->grid[y] == NULL) {
            for (int j = 0; j < y; j++) {
                free(map->grid[j]);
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
    } while (map->grid[up_y][up_x] != '.' ||
             (up_x == player->x && up_y == player->y));

    map->grid[up_y][up_x] = 'U';

    int down_x;
    int down_y;

    do {
        down_x = 1 + rand() % (map->width - 2);
        down_y = 1 + rand() % (map->height - 2);
    } while (map->grid[down_y][down_x] != '.' ||
             (down_x == player->x && down_y == player->y));

    map->grid[down_y][down_x] = 'D';

    int interior = (map->width - 2) * (map->height - 2);
    int target_entities = interior / 8;

    if (target_entities < 3) {
        target_entities = 3;
    }

    for (int i = 0; i < target_entities; i++) {
        int roll = rand() % 100;
        EntityType type;

        if (roll < 25) {
            type = ENTITY_ROCK;
        } else if (roll < 47) {
            type = ENTITY_BUSH;
        } else if (roll < 57) {
            type = ENTITY_PIT;
        } else if (roll < 67) {
            type = ENTITY_MEDKIT;
        } else if (roll < 75) {
            type = ENTITY_CRYSTAL;
        } else {
            type = ENTITY_MONSTER;
        }

        place_entity_randomly(map, type, depth);
    }

    if (medkit_multiplier > 1) {
        int extra = target_entities / 10;

        if (extra < 1) {
            extra = 1;
        }

        for (int i = 0; i < extra; i++) {
            place_entity_randomly(map, ENTITY_MEDKIT, depth);
        }
    }

    return map;
}

static void draw_map(GameMap *map) {
    printf("\nЭтаж глубины: %d\n", map->floors_completed);

    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            int dx = x - player->x;
            int dy = y - player->y;

            int vision = VISION_RADIUS;
            if (global_weather.type == WEATHER_FOG) {
                vision = 2;
            }

            if (dx * dx + dy * dy > vision * vision) {
                putchar('?');
            } else if (x == player->x && y == player->y) {
                putchar('@');
            } else {
                putchar(map->grid[y][x]);
            }
        }

        putchar('\n');
    }
}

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
    if (amount < 0) {
        amount = 0;
    }

    player->stamina -= amount;

    if (player->stamina < 0) {
        player->stamina = 0;
    }
}

static void event_message(char *last_event, size_t size, const char *message) {
    snprintf(last_event, size, "%s", message);
}

static int give_item(int item_id, int *resources_collected, char *last_event,
                     size_t last_event_size) {
    if (inventory_add_item(item_id)) {
        if (resources_collected != NULL) {
            (*resources_collected)++;
        }

        snprintf(last_event, last_event_size,
                 "Получено: %s.", item_names[item_id]);
        return 1;
    }

    event_message(last_event, last_event_size, "Рюкзак полон!");
    printf("Рюкзак полон!\n");
    return 0;
}

static void bush_drops(int *resources_collected, char *last_event,
                       size_t last_event_size) {
    int items[7];
    int count = 0;

    items[count++] = ITEM_WOOD;

    int stick_roll = rand() % 100;
    int sticks = stick_roll < 15 ? 1 : (stick_roll < 60 ? 2 : 3);

    for (int i = 0; i < sticks; i++) {
        items[count++] = ITEM_STICK;
    }

    items[count++] = (rand() % 2 == 0) ? ITEM_APPLE : ITEM_BERRY;

    int eggs = (rand() % 100 < 40) ? 1 : 2;

    for (int i = 0; i < eggs; i++) {
        items[count++] = ITEM_EGG;
    }

    for (int i = 0; i < count; i++) {
        give_item(items[i], resources_collected, last_event, last_event_size);
    }
}

static int damage_amount(int attack, int defense) {
    int damage = attack - defense / 2;
    return damage < 1 ? 1 : damage;
}

static void remove_entity_from_map(GameMap *map, Entity *entity) {
    if (map == NULL || entity == NULL) {
        return;
    }

    map->grid[entity->y][entity->x] = '.';
    entity->alive = 0;
}

static void spawn_nature_revenge(GameMap *map) {
    if (map == NULL || map->nature_revenge_triggered) {
        return;
    }

    if (map->resources_initial <= 0 ||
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

    printf("Гнев природы! На этаже пробудились Энты: %d.\n", spawned);
}

static void resolve_monster_attack(GameMap *map, Entity *monster, int *monsters_defeated,
                                   int *resources_collected,
                                   char *last_event,  size_t last_event_size) {
    int hero_attack = player_attack_value();
    int damage_to_monster = damage_amount(hero_attack,  monster->defense);
    monster->hp -= damage_to_monster;

    snprintf(last_event,  last_event_size, 
             "   %d .",  damage_to_monster);

    if (inventory_has_item(ITEM_MACE) && player->mace_durability > 0) {
        player->mace_durability--;

        if (player->mace_durability <= 0) {
            inventory_remove_item(ITEM_MACE);
            printf(" .\n");
        }
    }

    if (monster->hp <= 0) {
        int reward = BASE_REWARD_MULTIPLIER * map->floors_completed;
        (void)reward;
    }
}

static int fight_monster(GameMap *map, Entity *monster,
                         int *monsters_defeated, int *resources_collected,
                         char *last_event, size_t last_event_size) {
    int hero_attack = player_attack_value();
    int dealt = damage_amount(hero_attack, monster->defense);

    monster->hp -= dealt;
    snprintf(last_event, last_event_size,
             "Вы нанесли монстру %d урона.", dealt);

    if (inventory_has_item(ITEM_MACE) && player->mace_durability > 0) {
        player->mace_durability--;

        if (player->mace_durability == 0) {
            inventory_remove_item(ITEM_MACE);
            printf("Булава сломалась.\n");
        }
    }

    if (monster->hp <= 0) {
        int reward = BASE_REWARD_MULTIPLIER * map->floors_completed;
        player->gold += reward;

        (*monsters_defeated)++;
        printf("Монстр повержен! Награда: %d золота.\n", reward);

        if (rand() % 100 < 50) {
            int loot = (rand() % 2 == 0) ? ITEM_MUSHROOM : ITEM_CLOTH;
            give_item(loot, resources_collected, last_event, last_event_size);
        }

        if (monster->type == ENTITY_ENT) {
        } else {
            spawn_nature_revenge(map);
        }

        remove_entity_from_map(map, monster);
        return 0;
    }

    int damage_to_hero = damage_amount(monster->attack, player->defense);
    player->health -= damage_to_hero;

    snprintf(last_event, last_event_size,
             "Вы нанесли %d урона; получили %d урона.", dealt, damage_to_hero);

    if (player->health <= 0) {
        player->health = 0;
        return 1;
    }

    return 0;
}

static void collect_medkit(GameMap *map, Entity *entity, char *last_event,
                           size_t last_event_size) {
    player->health += 20;
    player->stamina += 15;

    if (player->health > player->max_health) {
        player->health = player->max_health;
    }
    if (player->stamina > player->max_stamina) {
        player->stamina = player->max_stamina;
    }

    player->x = entity->x;
    player->y = entity->y;

    remove_entity_from_map(map, entity);
    event_message(last_event, last_event_size,
                  "Вы собрали аптечку: восстановлены HP и выносливость.");
}

static void collect_resource(GameMap *map, Entity *entity,
                             int *resources_collected,
                             char *last_event, size_t last_event_size) {
    int damage = player_attack_value();
    entity->hp -= damage;

    if (entity->hp > 0) {
        snprintf(last_event, last_event_size,
                 "Вы нанесли объекту %d урона. Прочность: %d/%d.",
                 damage, entity->hp, entity->max_hp);
        return;
    }

    EntityType type = entity->type;
    int drop_item_id = entity->drop_item_id;

    remove_entity_from_map(map, entity);
    map->resources_destroyed++;

    if (type == ENTITY_BUSH) {
        printf("Вы разрубили куст.\n");
        bush_drops(resources_collected, last_event, last_event_size);
    } else {
        give_item(drop_item_id, resources_collected,
                  last_event, last_event_size);
    }

    spawn_nature_revenge(map);
}

static int adventure_action(GameMap *map, char cmd,
                            int *monsters_defeated,
                            int *resources_collected,
                            char *last_event, size_t last_event_size) {
    int new_x = player->x;
    int new_y = player->y;

    switch (cmd) {
        case 'W': new_y--; break;
        case 'A': new_x--; break;
        case 'S': new_y++; break;
        case 'D': new_x++; break;
        default:
            event_message(last_event, last_event_size, "Неверная команда.");
            return 0;
    }

    if (!inside_map(new_x, new_y, map->width, map->height) ||
        map->grid[new_y][new_x] == '#') {
        event_message(last_event, last_event_size, "Стена или граница карты.");
        return 0;
    }

    char destination = map->grid[new_y][new_x];

    if (destination == 'B' || destination == 'C' || destination == 'S' ||
        destination == 'M' || destination == 'E') {
        Entity *entity = find_entity(map, new_x, new_y);

        if (entity == NULL) {
            event_message(last_event, last_event_size, "Объект недоступен.");
            return 0;
        }
        if (entity->type == ENTITY_CRYSTAL) {
        event_message(last_event, last_event_size,
                  "Этот кристалл пока что разбить невозможно");
         printf("Этот кристалл пока что разбить невозможно\n");
        }

        spend_stamina(stamina_cost(2));

        if (entity->type == ENTITY_ROCK || entity->type == ENTITY_BUSH) {
            collect_resource(map, entity, resources_collected,
                             last_event, last_event_size);
        } else {
            if (fight_monster(map, entity, monsters_defeated,
                              resources_collected, last_event,
                              last_event_size)) {
                return 1;
            }
        }

        return player->stamina <= 0;
    }

    if (destination == '+') {
        Entity *entity = find_entity(map, new_x, new_y);

        if (entity != NULL) {
            collect_medkit(map, entity, last_event, last_event_size);
        }

        return 0;
    }

    if (destination == 'H') {
        player->x = new_x;
        player->y = new_y;
        spend_stamina(stamina_cost(10));
        event_message(last_event, last_event_size,
                      "Вы провалились в яму и потеряли 10 ед. выносливости.");
        return player->stamina <= 0;
    }

    if (destination == 'D') {
        spend_stamina(stamina_cost(1));

        if (player->stamina <= 0) {
            return 1;
        }

        int old_depth = map->floors_completed;
        int reward = BASE_REWARD_MULTIPLIER * old_depth;

        player->gold += reward;
        printf("Вы спускаетесь глубже. Найдено сокровище: +%d золота!\n",
               reward);

        update_time(1);

        event_message(last_event,  last_event_size,  "Спуск на следующий этаж.");
        return 2;
    }

    if (destination == 'U') {
        player->x = new_x;
        player->y = new_y;
        spend_stamina(stamina_cost(1));
        event_message(last_event, last_event_size,
                      "Вы поднялись к лестнице выхода.");
        return player->stamina <= 0;
    }

    player->x = new_x;
    player->y = new_y;
    spend_stamina(stamina_cost(1));

    if (player->stamina <= 0) {
        return 1;
    }

    event_message(last_event, last_event_size, "Вы переместились.");
    return 0;
}

void end_adventure(GameMap *map, int emergency) {
    int depth = map != NULL ? map->floors_completed : 1;

    if (player != NULL) {
        append_adventure_diary(current_day, depth, 0, 0, emergency);
    }

    free_map(map);

    if (emergency) {
        printf("\n*** ОБМОРОК ***\n");
        printf("Вы упали без сил! Спасатели забрали половину золота.\n");

        if (player != NULL) {
            player->gold /= 2;
            sleep_until_morning();
            player->stamina = player->max_stamina;
            player->health = player->max_health;
            printf("Вы проснулись дома на следующее утро.\n");
        }
    } else {
        printf("\nВы успешно вернулись домой.\n");
    }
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
        printf("Сейчас ночь (02:00–08:00). Идите спать, утром отправитесь в приключение.\n");
        return;
    }

    printf("Начало приключения... Текущая погода: %s\n",
           get_weather_name(global_weather.type));

    GameMap *map = generate_floor(1, 1);
    if (map == NULL) {
        printf("Ошибка генерации карты.\n");
        return;
    }

    int monsters_defeated = 0;
    int resources_collected = 0;
    int running = 1;
    int emergency = 0;
    int medkit_multiplier = 1;
    char last_event[256] = "Поход начался.";

    while (running) {
        if (player->stamina <= 0 || player->health <= 0 ||
            (current_hour >= 2 && current_hour < 8)) {
            emergency = 1;
            break;
        }

        draw_map(map);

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

        printf("Последнее событие: %s\n", last_event);

        char input[32];
        printf("Команда (W/A/S/D/Q): ");
        read_line(input, sizeof(input));

        char cmd = input[0];
        if (cmd >= 'a' && cmd <= 'z') {
            cmd = (char)(cmd - 'a' + 'A');
        }

        if (cmd == 'Q') {
            if (map->grid[player->y][player->x] == 'U') {
                append_adventure_diary(current_day, map->floors_completed,
                                       resources_collected, monsters_defeated, 0);
                free_map(map);
                printf("\nВы успешно вернулись домой.\n");
                return;
            }

            event_message(last_event, sizeof(last_event),
                          "Чтобы уйти домой, нужно встать на лестницу U.");
            continue;
        }

        int result = adventure_action(
            map, cmd, &monsters_defeated, &resources_collected,
            last_event, sizeof(last_event)
        );

        if (result == 2) {
            int old_depth = map->floors_completed;
            int gentle_floor =
                map->resources_initial > 0 &&
                map->resources_destroyed * 10 < map->resources_initial;

            medkit_multiplier = gentle_floor ? 2 : 1;

            free_map(map);
            map = generate_floor(old_depth + 1, medkit_multiplier);

            if (map == NULL) {
                printf("Не удалось создать следующий этаж.\n");
                return;
            }

            snprintf(last_event, sizeof(last_event),
                     "Вы перешли на этаж глубины %d.", old_depth + 1);
            continue;
        }

        if (result == 1 || player->stamina <= 0 || player->health <= 0) {
            emergency = 1;
            break;
        }
    }

    append_adventure_diary(current_day, map->floors_completed,
                           resources_collected, monsters_defeated, emergency);
    free_map(map);

    if (emergency) {
        printf("\n*** ОБМОРОК ***\n");
        printf("Вы упали без сил! Спасатели забрали половину золота.\n");

        player->gold /= 2;
        sleep_until_morning();
        player->stamina = player->max_stamina;
        player->health = player->max_health;
        printf("Вы проснулись дома.\n");
    }
}
