#ifndef STATS_H
#define STATS_H

#include <stdio.h>
#include <time.h>

#define ACHIEVEMENT_COUNT 13
#define MENU_OPTION_COUNT 18

typedef struct Stats {
    long long total_steps;

    int trees_collected;
    int stones_collected;
    int medkits_collected;

    int monsters_defeated;
    int ents_defeated;

    int max_floor;
    int max_damage_dealt;
    int max_damage_received;

    // -1 означает, что рекорд скорости ещё не установлен.
    long long best_floor_seconds;

    long long total_game_seconds;
} Stats;

typedef enum {
    ACH_HELLO_WORLD = 0,
    ACH_MENU_EXPLORER,
    ACH_MINER,
    ACH_FIRST_BLOOD,
    ACH_NATURE_WRATH,
    ACH_STICK_COLLECTOR,
    ACH_ENT_SLAYER,
    ACH_WALL,
    ACH_FLOOR_5,
    ACH_FLOOR_15,
    ACH_RICH,
    ACH_HOME,
    ACH_PIT
} AchievementId;

void stats_start_session(void);
void stats_commit_session(void);
long long stats_current_game_seconds(void);

void stats_print(void);

int stats_write(FILE *file, const Stats *stats);
int stats_read(FILE *file, Stats *stats);

void achievement_unlock(AchievementId id);
void achievement_mark_menu_option(int zero_based_option);

void stats_record_step(void);
void stats_record_item(int item_id);
void stats_record_medkit(void);
void stats_record_damage_dealt(int damage);
void stats_record_damage_received(int damage);
void stats_record_monster_kill(int is_ent);
void stats_record_nature_wrath(void);
void stats_record_wall_attempt(void);
void stats_record_pit(void);
void stats_record_floor_enter(int floor);
void stats_record_floor_complete(void);
void stats_record_home_return(void);

#endif