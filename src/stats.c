#include "stats.h"
#include "player.h"

#include <stddef.h>
#include <string.h>

typedef enum {
    STAT_VALUE_INT,
    STAT_VALUE_LONG_LONG
} StatValueType;

typedef struct {
    const char *label;
    size_t offset;
    StatValueType type;
} StatDescriptor;

#define STAT_INT_FIELD(field, text) \
    { text, offsetof(Stats, field), STAT_VALUE_INT }

#define STAT_LLONG_FIELD(field, text) \
    { text, offsetof(Stats, field), STAT_VALUE_LONG_LONG }

static const StatDescriptor stat_catalog[] = {
    STAT_LLONG_FIELD(total_steps, "Шагов в походах"),
    STAT_INT_FIELD(trees_collected, "Добыто дерева"),
    STAT_INT_FIELD(stones_collected, "Добыто камней"),
    STAT_INT_FIELD(medkits_collected, "Собрано аптечек"),
    STAT_INT_FIELD(monsters_defeated, "Побеждено монстров"),
    STAT_INT_FIELD(ents_defeated, "Побеждено Энтов"),
    STAT_INT_FIELD(max_floor, "Максимальный этаж"),
    STAT_INT_FIELD(max_damage_dealt, "Максимальный нанесённый урон"),
    STAT_INT_FIELD(max_damage_received, "Максимальный полученный урон"),
    STAT_LLONG_FIELD(best_floor_seconds, "Рекорд скорости этажа, сек."),
    STAT_LLONG_FIELD(total_game_seconds, "Общее время игры, сек.")
};

#define STAT_COUNT (sizeof(stat_catalog) / sizeof(stat_catalog[0]))

typedef struct {
    const char *name;
    int gold_reward;
} AchievementDescriptor;

static const AchievementDescriptor achievement_catalog[ACHIEVEMENT_COUNT] = {
    { "Привет мир", 25 },
    { "Любопытной Варваре...", 25 },
    { "Шахтёр", 25 },
    { "Первая кровь", 25 },
    { "Жадина говядина", 25 },
    { "Палка-стрелялка", 25 },
    { "Йаванна будет недовольна", 25 },
    { "Это не платформа 9 3/4", 25 },
    { "Новичок", 25 },
    { "Спелеолог", 25 },
    { "Богач", 25 },
    { "В гостях хорошо, а дома лучше", 25 },
    { "Смотри под ноги", 25 }
};

static time_t session_started_at;
static time_t floor_started_at;
static int floor_timer_active;

static const void *stat_field_const(const Stats *stats,
                                    const StatDescriptor *descriptor) {
    return (const char *)stats + descriptor->offset;
}

static void *stat_field(Stats *stats, const StatDescriptor *descriptor) {
    return (char *)stats + descriptor->offset;
}

void stats_start_session(void) {
    session_started_at = time(NULL);
}

long long stats_current_game_seconds(void) {
    long long total = player != NULL
        ? player->stats.total_game_seconds
        : 0;

    if (session_started_at != 0) {
        time_t now = time(NULL);
        if (now > session_started_at) {
            total += (long long)(now - session_started_at);
        }
    }

    return total;
}

void stats_commit_session(void) {
    if (player == NULL || session_started_at == 0) {
        return;
    }

    time_t now = time(NULL);

    if (now > session_started_at) {
        player->stats.total_game_seconds +=
            (long long)(now - session_started_at);
    }

    session_started_at = now;
}

void stats_print(void) {
    if (player == NULL) {
        printf("Нет персонажа — статистика недоступна.\n");
        return;
    }

    printf("\n========== СТАТИСТИКА ==========\n");

    for (size_t i = 0; i < STAT_COUNT; i++) {
        const StatDescriptor *descriptor = &stat_catalog[i];

        if (descriptor->type == STAT_VALUE_LONG_LONG) {
            long long value;

            if (strcmp(descriptor->label, "Общее время игры, сек.") == 0) {
                value = stats_current_game_seconds();
            } else {
                value = *(const long long *)
                    stat_field_const(&player->stats, descriptor);
            }

            if (descriptor->offset ==
                offsetof(Stats, best_floor_seconds) && value < 0) {
                printf("%s: пока не установлен\n", descriptor->label);
            } else {
                printf("%s: %lld\n", descriptor->label, value);
            }
        } else {
            int value = *(const int *)
                stat_field_const(&player->stats, descriptor);

            printf("%s: %d\n", descriptor->label, value);
        }
    }

    printf("\nДостижения:\n");

    for (int i = 0; i < ACHIEVEMENT_COUNT; i++) {
        printf("[%c] %s\n",
               player->achievements[i] ? 'X' : ' ',
               achievement_catalog[i].name);
    }

    printf("================================\n");
}

//Запись каждого показателя — отдельной строкой. Порядок строк определяется stat_catalog
int stats_write(FILE *file, const Stats *stats) {
    if (file == NULL || stats == NULL) {
        return 0;
    }

    for (size_t i = 0; i < STAT_COUNT; i++) {
        const StatDescriptor *descriptor = &stat_catalog[i];

        if (descriptor->type == STAT_VALUE_LONG_LONG) {
            long long value = *(const long long *)
                stat_field_const(stats, descriptor);

            if (fprintf(file, "%lld\n", value) < 0) {
                return 0;
            }
        } else {
            int value = *(const int *)
                stat_field_const(stats, descriptor);

            if (fprintf(file, "%d\n", value) < 0) {
                return 0;
            }
        }
    }

    return 1;
}

int stats_read(FILE *file, Stats *stats) {
    if (file == NULL || stats == NULL) {
        return 0;
    }

    Stats loaded = {0};

    for (size_t i = 0; i < STAT_COUNT; i++) {
        const StatDescriptor *descriptor = &stat_catalog[i];

        if (descriptor->type == STAT_VALUE_LONG_LONG) {
            long long value;

            if (fscanf(file, "%lld", &value) != 1) {
                return 0;
            }

            *(long long *)stat_field(&loaded, descriptor) = value;
        } else {
            int value;

            if (fscanf(file, "%d", &value) != 1) {
                return 0;
            }

            *(int *)stat_field(&loaded, descriptor) = value;
        }
    }

    if (loaded.total_steps < 0 ||
        loaded.trees_collected < 0 ||
        loaded.stones_collected < 0 ||
        loaded.medkits_collected < 0 ||
        loaded.monsters_defeated < 0 ||
        loaded.ents_defeated < 0 ||
        loaded.max_floor < 0 ||
        loaded.max_damage_dealt < 0 ||
        loaded.max_damage_received < 0 ||
        loaded.best_floor_seconds < -1 ||
        loaded.total_game_seconds < 0) {
        return 0;
    }

    *stats = loaded;
    return 1;
}

void achievement_unlock(AchievementId id) {
    if (player == NULL || id < 0 || id >= ACHIEVEMENT_COUNT) {
        return;
    }

    if (player->achievements[id]) {
        return;
    }

    player->achievements[id] = 1;
    player->gold += achievement_catalog[id].gold_reward;

    printf("\nДостижение получено: %s! Награда: %d золота.\n",
           achievement_catalog[id].name,
           achievement_catalog[id].gold_reward);
}

void achievement_mark_menu_option(int zero_based_option) {
    if (player == NULL ||
        zero_based_option < 0 ||
        zero_based_option >= MENU_OPTION_COUNT) {
        return;
    }

    player->menu_seen_mask |= (1u << zero_based_option);

    unsigned int required_mask = (1u << MENU_OPTION_COUNT) - 1u;

    if ((player->menu_seen_mask & required_mask) == required_mask) {
        achievement_unlock(ACH_MENU_EXPLORER);
    }
}

void stats_record_step(void) {
    if (player != NULL) {
        player->stats.total_steps++;
    }
}

void stats_record_item(int item_id) {
    if (player == NULL) {
        return;
    }

    if (item_id == ITEM_WOOD) {
        player->stats.trees_collected++;
    } else if (item_id == ITEM_STONE) {
        player->stats.stones_collected++;
        achievement_unlock(ACH_MINER);
    } else if (item_id == ITEM_STICK) {
        achievement_unlock(ACH_STICK_COLLECTOR);
    }
}

void stats_record_medkit(void) {
    if (player != NULL) {
        player->stats.medkits_collected++;
    }
}

void stats_record_damage_dealt(int damage) {
    if (player != NULL && damage > player->stats.max_damage_dealt) {
        player->stats.max_damage_dealt = damage;
    }
}

void stats_record_damage_received(int damage) {
    if (player != NULL && damage > player->stats.max_damage_received) {
        player->stats.max_damage_received = damage;
    }
}

void stats_record_monster_kill(int is_ent) {
    if (player == NULL) {
        return;
    }

    if (is_ent) {
        player->stats.ents_defeated++;
        achievement_unlock(ACH_ENT_SLAYER);
    } else {
        player->stats.monsters_defeated++;
        achievement_unlock(ACH_FIRST_BLOOD);
    }
}

void stats_record_nature_wrath(void) {
    achievement_unlock(ACH_NATURE_WRATH);
}

void stats_record_wall_attempt(void) {
    achievement_unlock(ACH_WALL);
}

void stats_record_pit(void) {
    achievement_unlock(ACH_PIT);
}

void stats_record_floor_enter(int floor) {
    floor_started_at = time(NULL);
    floor_timer_active = 1;

    if (player == NULL) {
        return;
    }

    if (floor > player->stats.max_floor) {
        player->stats.max_floor = floor;
    }

    if (floor >= 5) {
        achievement_unlock(ACH_FLOOR_5);
    }

    if (floor >= 15) {
        achievement_unlock(ACH_FLOOR_15);
    }
}

void stats_record_floor_complete(void) {
    if (!floor_timer_active || player == NULL) {
        return;
    }

    time_t now = time(NULL);

    if (now >= floor_started_at) {
        long long elapsed = (long long)(now - floor_started_at);

        if (player->stats.best_floor_seconds < 0 ||
            elapsed < player->stats.best_floor_seconds) {
            player->stats.best_floor_seconds = elapsed;
        }
    }

    floor_timer_active = 0;
}

void stats_record_home_return(void) {
    achievement_unlock(ACH_HOME);
}