#ifndef PLAYER_H
#define PLAYER_H

#include "utils.h"
#include "stats.h"

#define MAX_NAME_LEN 64
#define INVENTORY_SIZE 10
#define MAX_ITEMS 13

typedef enum {
    ITEM_EMPTY = 0,
    ITEM_WOOD,
    ITEM_STONE,
    ITEM_SEEDS,
    ITEM_BERRY,
    ITEM_STICK,
    ITEM_MUSHROOM,
    ITEM_APPLE,
    ITEM_EGG,
    ITEM_CLOTH,
    ITEM_BANDAGE,
    ITEM_JACKET,
    ITEM_MACE
} ItemId;

typedef struct {
    char name[MAX_NAME_LEN];
    int health;
    int max_health;
    int stamina;
    int max_stamina;
    int gold;
    int x;
    int y;
    int attack;
    int defense;
    int inventory[INVENTORY_SIZE];
    int mace_durability;
    Stats stats;
    int achievements[ACHIEVEMENT_COUNT];
    unsigned int menu_seen_mask;
} Player;

extern Player* player;

void create_player();
void delete_player();
void show_player_card();
void load_item_names();
void view_inventory();
void put_item();
void remove_item();
void clear_trash();
void search_item_by_name();
void write_diary();
void count_resources();
int inventory_add_item(int item_id);
int inventory_has_item(int item_id);
int inventory_remove_item(int item_id);
int player_has_jacket();
int player_attack_value();
void use_inventory_item();
void craft_items();
void append_adventure_diary(
    int day,
    int depth,
    int resources_collected,
    int monsters_defeated,
    int emergency
);
int save_game(const char *filename);
int load_game(const char *filename);

extern char item_names[MAX_ITEMS][MAX_NAME_LEN];

#endif
