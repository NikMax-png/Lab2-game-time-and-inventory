#include "player.h"
#include "stats.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

extern int current_day;
extern int current_hour;

#define SAVE_MAGIC "GAME_SAVE_V1"

// Вспомогательная функция для пропуска комментариев (строк, начинающихся с #) и пробелов
static void skip_comments_and_whitespace(FILE *f) {
    int c;
    while ((c = fgetc(f)) != EOF) {
        if (c == '#') {
            // Пропускает всё до конца строки
            while ((c = fgetc(f)) != EOF && c != '\n') {}
        } else if (!isspace((unsigned char)c)) {
            // Если встретился не пробел и не комментарий, возвращает символ обратно в поток
            ungetc(c, f);
            break;
        }
    }
}

static int valid_player_data(const Player *p, int day, int hour) {
    if (p->name[0] == '\0' ||
        p->health < 0 || p->max_health <= 0 ||
        p->health > p->max_health ||
        p->stamina < 0 || p->max_stamina <= 0 ||
        p->stamina > p->max_stamina ||
        p->attack < 0 || p->defense < 0 ||
        p->gold < 0 || day < 1 || hour < 0 || hour > 23) {
        return 0;
    }
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (p->inventory[i] < 0 || p->inventory[i] >= MAX_ITEMS) {
            return 0;
        }
    }
    for (int i = 0; i < ACHIEVEMENT_COUNT; i++) {
        if (p->achievements[i] != 0 && p->achievements[i] != 1) {
            return 0;
        }
    }
    return 1;
}

int save_game(const char *filename) {
    if (player == NULL) {
        printf("Нельзя сохранить: персонаж не создан.\n");
        return 0;
    }
    if (filename == NULL || filename[0] == '\0') {
        printf("Не задано имя файла сохранения.\n");
        return 0;
    }

    stats_commit_session();
    FILE *file = fopen(filename, "w");
    if (file == NULL) {
        printf("Не удалось открыть файл сохранения для записи.\n");
        return 0;
    }

    int ok = 1;
    ok &= fprintf(file, "%s\n", SAVE_MAGIC) > 0;
    ok &= fprintf(file, "%s\n", player->name) > 0;

    ok &= fprintf(file, "# Здоровье, Макс. здоровье, Выносливость, Макс. выносливость\n") > 0;
    ok &= fprintf(file, "%d %d %d %d\n",
        player->health, player->max_health,
        player->stamina, player->max_stamina) > 0;

    ok &= fprintf(file, "# Золото, Атака, Защита, Координата X, Координата Y, Прочность булавы\n") > 0;
    ok &= fprintf(file, "%d %d %d %d %d %d\n",
        player->gold, player->attack, player->defense,
        player->x, player->y, player->mace_durability) > 0;

    ok &= fprintf(file, "# Инвентарь (предметы)\n") > 0;
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        ok &= fprintf(file, "%d%c",
            player->inventory[i],
            i + 1 == INVENTORY_SIZE ? '\n' : ' ') > 0;
    }

    ok &= fprintf(file, "# Всего шагов, Деревьев, Камней, Аптечек, Монстров, Энтов, Макс. этаж, Макс. урон, Лучшее время этажа\n") > 0;
    ok &= fprintf(file, "%lld %d %d %d %d %d %d %d %lld\n",
        player->stats.total_steps,
        player->stats.trees_collected,
        player->stats.stones_collected,
        player->stats.medkits_collected,
        player->stats.monsters_defeated,
        player->stats.ents_defeated,
        player->stats.max_floor,
        player->stats.max_damage_dealt,
        player->stats.best_floor_seconds) > 0;

    ok &= fprintf(file, "# Макс. полученный урон, Всего секунд в игре, Текущий день\n") > 0;
    ok &= fprintf(file, "%d %lld %d\n",
        player->stats.max_damage_received,
        player->stats.total_game_seconds,
        current_day) > 0;

    ok &= fprintf(file, "# Текущий час\n") > 0;
    ok &= fprintf(file, "%d\n", current_hour) > 0;

    ok &= fprintf(file, "# Достижения\n") > 0;
    for (int i = 0; i < ACHIEVEMENT_COUNT; i++) {
        ok &= fprintf(file, "%d%c",
            player->achievements[i],
            i + 1 == ACHIEVEMENT_COUNT ? '\n' : ' ') > 0;
    }

    ok &= fprintf(file, "# Маска просмотренных пуктов в меню\n") > 0;
    ok &= fprintf(file, "%u\n", player->menu_seen_mask) > 0;

    if (fclose(file) != 0) {
        ok = 0;
    }

    if (!ok) {
        printf("Ошибка записи файла сохранения.\n");
        return 0;
    }

    printf("Персонаж сохранён в файл %s.\n", filename);
    stats_start_session();
    return 1;
}

int load_game(const char *filename) {
    if (filename == NULL || filename[0] == '\0') {
        printf("Не задано имя файла сохранения.\n");
        return 0;
    }

    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        printf("Файл сохранения \"%s\" не найден или недоступен.\n", filename);
        return 0;
    }

    Player temp;
    memset(&temp, 0, sizeof(temp));
    char magic[64];
    char name[MAX_NAME_LEN];
    int day, hour;
    int parsed = 1;

    parsed &= fscanf(file, "%63s", magic) == 1;
    skip_comments_and_whitespace(file); // Пропускает возможные комментарии перед именем
    parsed &= fgets(name, sizeof(name), file) != NULL;

    if (parsed) {
        name[strcspn(name, "\r\n")] = '\0';
        snprintf(temp.name, sizeof(temp.name), "%s", name);
    }

    // Далее перед каждым блоком чисел вызывается skip_comments_and_whitespace
    skip_comments_and_whitespace(file);
    parsed &= fscanf(file, "%d %d %d %d",
        &temp.health, &temp.max_health,
        &temp.stamina, &temp.max_stamina) == 4;

    skip_comments_and_whitespace(file);
    parsed &= fscanf(file, "%d %d %d %d %d %d",
        &temp.gold, &temp.attack, &temp.defense,
        &temp.x, &temp.y, &temp.mace_durability) == 6;

    skip_comments_and_whitespace(file);
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        parsed &= fscanf(file, "%d", &temp.inventory[i]) == 1;
    }

    skip_comments_and_whitespace(file);
    parsed &= fscanf(file, "%lld %d %d %d %d %d %d %d %lld",
        &temp.stats.total_steps,
        &temp.stats.trees_collected,
        &temp.stats.stones_collected,
        &temp.stats.medkits_collected,
        &temp.stats.monsters_defeated,
        &temp.stats.ents_defeated,
        &temp.stats.max_floor,
        &temp.stats.max_damage_dealt,
        &temp.stats.best_floor_seconds) == 9;

    skip_comments_and_whitespace(file);
    parsed &= fscanf(file, "%d %lld %d",
        &temp.stats.max_damage_received,
        &temp.stats.total_game_seconds,
        &day) == 3;

    skip_comments_and_whitespace(file);
    parsed &= fscanf(file, "%d", &hour) == 1;

    skip_comments_and_whitespace(file);
    for (int i = 0; i < ACHIEVEMENT_COUNT; i++) {
        parsed &= fscanf(file, "%d", &temp.achievements[i]) == 1;
    }

    skip_comments_and_whitespace(file);
    parsed &= fscanf(file, "%u", &temp.menu_seen_mask) == 1;

    fclose(file);

    if (!parsed ||
        strcmp(magic, SAVE_MAGIC) != 0 ||
        !valid_player_data(&temp, day, hour) ||
        temp.stats.total_steps < 0 ||
        temp.stats.total_game_seconds < 0 ||
        temp.stats.best_floor_seconds < -1) {
        printf("Файл сохранения повреждён или имеет неподдерживаемый формат.\n");
        return 0;
    }

    Player *new_player = malloc(sizeof(*new_player));
    if (new_player == NULL) {
        printf("Недостаточно памяти для загрузки персонажа.\n");
        return 0;
    }
    *new_player = temp;

    // Текущий персонаж заменяется только после успешного чтения и проверки файла. На диск ничего не записывается при загрузке.
    if (player != NULL) {
        stats_commit_session();
        free(player);
    }
    player = new_player;
    current_day = day;
    current_hour = hour;
    
    printf("Персонаж \"%s\" загружен из %s.\n", player->name, filename);
    return 1;
}