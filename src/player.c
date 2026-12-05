#include "player.h"

Player* player = NULL;
char item_names[MAX_ITEMS][MAX_NAME_LEN];

void load_item_names() {
    static const char *defaults[MAX_ITEMS] = {
        "Пусто", "Дерево", "Камень", "Семена", "Ягода",
        "Палка", "Гриб", "Яблоко", "Яйцо", "Ткань", 
        "Повязка", "Куртка", "Булава"
    };
    for (int i = 0; i < MAX_ITEMS; i++) {
        snprintf(item_names[i], MAX_NAME_LEN, "%s", defaults[i]);
    }

    FILE *file = fopen("items.txt", "r");
    if (file == NULL) return;

    int id;
    char name[MAX_NAME_LEN];
    while (fscanf(file, "%d %63s", &id, name) == 2) {
        if (id >= 0 && id < MAX_ITEMS) {
            snprintf(item_names[id], MAX_NAME_LEN, "%s", name);
        }
    }
    fclose(file);
}

void create_player() {
    if (player != NULL) {
        char confirm[10];
        printf("Персонаж уже существует. Вы уверены, что хотите удалить его и создать нового? (y/n): ");
        read_line(confirm, sizeof(confirm));
        if (confirm[0] != 'y' && confirm[0] != 'Y') {
            printf("Отменено.\n");
            return;
        }
        printf("Освобождение памяти по адресу: %p\n", (void*)player);
        free(player);
        player = NULL;
    }

    player = malloc(sizeof(Player));
    if (!player) {
        printf("Ошибка выделения памяти!\n");
        return;
    }

    printf("Введите имя героя: ");
    read_line(player->name, MAX_NAME_LEN);
    if (strlen(player->name) == 0) strcpy(player->name, "Герой");

    player->health = 100;
    player->max_health = 100;
    player->stamina = 250;
    player->max_stamina = 250;
    player->attack = 5;
    player->defense = 2;
    player->gold = 10;
    player->x = 0;
    player->y = 0;
    player->mace_durability = 100;
    
    for(int i=0; i<INVENTORY_SIZE; i++) player->inventory[i] = 0;

    printf("Персонаж %s создан.\n", player->name);
}

void delete_player() {
    if (player != NULL) {
        printf("Удаление персонажа %s...\n", player->name);
        printf("Освобождение памяти по адресу: %p\n", (void*)player);
        free(player);
        player = NULL;
    } else {
        printf("Нет персонажа для удаления.\n");
    }
}

void show_player_card() {
    if (player == NULL) {
        printf("Ошибка: Персонаж не создан.\n");
        return;
    }

    time_t now = time(NULL);
    struct tm *local = localtime(&now);
    char timestamp[64] = "N/A";
    if (local) strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", local);

    printf("\n=== КАРТОЧКА ПЕРСОНАЖА ===\n");
    printf("Имя: %s\n", player->name);
    printf("Здоровье: %d/%d\n", player->health, player->max_health);
    printf("Выносливость: %d/%d\n", player->stamina, player->max_stamina);
    printf("Золото: %d\n", player->gold);
    printf("Дата и время системы: %s\n", timestamp);
    printf("Игровое время: День %d, %02d:00\n", current_day, current_hour);
    printf("Инвентарь:\n");
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        int id = player->inventory[i];
        const char *name =
               (id >= 0 && id < MAX_ITEMS) ? item_names[id] :  "Неизвестный предмет";
        printf("   %d:  [%d]  %s\n",  i,  id,  name);
    }

    if (inventory_has_item(ITEM_MACE)) {
        printf(" :  %d/100\n",  player->mace_durability);
    }
    printf("===========================\n");
}

void view_inventory() {
    if (player == NULL) { printf("Нет персонажа.\n"); return; }
    show_player_card();
}

int inventory_add_item(int item_id) {
    if (player == NULL || item_id <= ITEM_EMPTY || item_id >= MAX_ITEMS) {
        return 0;
    }

    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (player->inventory[i] == ITEM_EMPTY) {
            player->inventory[i] = item_id;

            if (item_id == ITEM_MACE) {
                player->mace_durability = 100;
            }

            return 1;
        }
    }

    return 0;
}

int inventory_has_item(int item_id) {
    if (player == NULL) {
        return 0;
    }

    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (player->inventory[i] == item_id) {
            return 1;
        }
    }

    return 0;
}

int inventory_remove_item(int item_id) {
    if (player == NULL) {
        return 0;
    }

    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (player->inventory[i] == item_id) {
            player->inventory[i] = ITEM_EMPTY;
            return 1;
        }
    }

    return 0;
}

int player_has_jacket(void) {
    return inventory_has_item(ITEM_JACKET);
}

int player_attack_value(void) {
    if (player == NULL) {
        return 1;
    }

    int result = player->attack;

    if (inventory_has_item(ITEM_MACE) && player->mace_durability > 0) {
        result += 3;
    }

    return result;
}

void put_item() {
    if (player == NULL) { printf("Нет персонажа.\n"); return; }
    int index, item_id;
    printf("Введите индекс слота (0-%d): ", INVENTORY_SIZE - 1);
    scanf("%d", &index);
    clear_stdin();
    if (index < 0 || index >= INVENTORY_SIZE) { printf("Некорректный индекс.\n"); return; }
    
    printf("Введите ID предмета (0-%d): ", MAX_ITEMS - 1);
    scanf("%d", &item_id);
    clear_stdin();
    if (item_id < 0 || item_id >= MAX_ITEMS) { printf("Некорректный ID.\n"); return; }

    player->inventory[index] = item_id;
    printf("Предмет %s добавлен.\n", item_names[item_id]);
}

void remove_item() {
    if (player == NULL) { printf("Нет персонажа.\n"); return; }
    int index;
    printf("Введите индекс слота для очистки: ");
    scanf("%d", &index);
    clear_stdin();
    if (index >= 0 && index < INVENTORY_SIZE) {
        player->inventory[index] = 0;
        printf("Слот очищен.\n");
    }
}

void clear_trash() {
    if (player == NULL) { printf("Нет персонажа.\n"); return; }
    int item_id, count = 0;
    printf("Введите ID предмета для массового удаления: ");
    scanf("%d", &item_id);
    clear_stdin();
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (player->inventory[i] == item_id) {
            player->inventory[i] = 0;
            count++;
        }
    }
    printf("Удалено %d предметов.\n", count);
}

void search_item_by_name() {
    if (player == NULL) { printf("Нет персонажа.\n"); return; }
    char name[MAX_NAME_LEN];
    printf("Введите название предмета: ");
    read_line(name, MAX_NAME_LEN);
    
    int found_id = -1;
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (strcmp(item_names[i], name) == 0) { found_id = i; break; }
    }
    if (found_id < 0) { printf("Такого предмета нет в базе.\n"); return; }

    int found = 0;
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (player->inventory[i] == found_id) {
            printf("\"%s\" найден в слоте %d\n", name, i);
            found = 1;
        }
    }
    if (!found) printf("В рюкзаке данного предмета нет.\n");
}

static int consume_items(int item_id, int amount) {
    if (player == NULL || amount <= 0) {
        return 0;
    }

    int count = 0;
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (player->inventory[i] == item_id) {
            count++;
        }
    }

    if (count < amount) {
        return 0;
    }

    for (int i = 0; i < INVENTORY_SIZE && amount > 0; i++) {
        if (player->inventory[i] == item_id) {
            player->inventory[i] = ITEM_EMPTY;
            amount--;
        }
    }

    return 1;
}

static int inventory_free_slots(void) {
    int free_slots = 0;

    if (player == NULL) {
        return 0;
    }

    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (player->inventory[i] == ITEM_EMPTY) {
            free_slots++;
        }
    }

    return free_slots;
}

void craft_items() {
    if (player == NULL) {
        printf("Нет персонажа.\n");
        return;
    }

    printf("\n=== КРАФТ ===\n");
    printf("[1] 1 Дерево -> 5 Палок\n");
    printf("[2] 2 Палки + 1 Камень -> Булава\n");
    printf("[3] 2 Ткани -> Повязка\n");
    printf("[4] 4 Ткани -> Куртка\n");
    printf("[0] Назад\n");
    printf("Выбор: ");

    int choice;
    if (scanf("%d", &choice) != 1) {
        clear_stdin();
        printf("Некорректный ввод.\n");
        return;
    }
    clear_stdin();

    if (choice == 0) {
        return;
    }

    int required_slots = 0;

    if (choice == 1) {
        required_slots = 4; 
    } else if (choice == 2 || choice == 3 || choice == 4) {
        required_slots = 1;
    } else {
        printf("Неизвестный рецепт.\n");
        return;
    }

    if (inventory_free_slots() < required_slots) {
        printf("Недостаточно свободного места в рюкзаке.\n");
        return;
    }

    if (choice == 1) {
        if (!consume_items(ITEM_WOOD, 1)) {
            printf("Не хватает дерева.\n");
            return;
        }

        for (int i = 0; i < 5; i++) {
            inventory_add_item(ITEM_STICK);
        }

        printf("Изготовлено 5 палок.\n");
    } else if (choice == 2) {
        if (!inventory_has_item(ITEM_MACE) &&
            inventory_free_slots() < 1) {
            printf("Нет места для булавы.\n");
            return;
        }

        if (!consume_items(ITEM_STICK, 2) ||
            !consume_items(ITEM_STONE, 1)) {
            printf("Для булавы нужны 2 палки и 1 камень.\n");
            return;
        }

        if (!inventory_add_item(ITEM_MACE)) {
            printf("Рюкзак полон.\n");
            return;
        }

        printf("Создана булава. Она выдерживает 100 ударов по монстрам.\n");
    } else if (choice == 3) {
        if (!consume_items(ITEM_CLOTH, 2)) {
            printf("Для повязки нужны 2 ткани.\n");
            return;
        }

        inventory_add_item(ITEM_BANDAGE);
        printf("Изготовлена повязка.\n");
    } else {
        if (!consume_items(ITEM_CLOTH, 4)) {
            printf("Для куртки нужны 4 ткани.\n");
            return;
        }

        inventory_add_item(ITEM_JACKET);
        printf("Изготовлена куртка. Она защищает от холода.\n");
    }
}

void use_inventory_item() {
    if (player == NULL) {
        printf("Нет персонажа.\n");
        return;
    }

    int index;

    printf("Введите индекс слота с предметом: ");
    if (scanf("%d", &index) != 1) {
        clear_stdin();
        printf("Некорректный ввод.\n");
        return;
    }
    clear_stdin();

    if (index < 0 || index >= INVENTORY_SIZE ||
        player->inventory[index] == ITEM_EMPTY) {
        printf("В этом слоте нет предмета.\n");
        return;
    }

    int item_id = player->inventory[index];

    if (item_id == ITEM_APPLE) {
        player->health += 15;
        player->stamina += 10;
    } else if (item_id == ITEM_BERRY) {
        player->health += 8;
    } else if (item_id == ITEM_BANDAGE) {
        player->health += 10;
    } else if (item_id == ITEM_MUSHROOM) {
        int effect = rand() % 3;

        if (effect == 0) {
            player->health += 10;
            printf("Гриб оказался полезным: +10 HP.\n");
        } else if (effect == 1) {
            printf("Гриб не оказал эффекта.\n");
        } else {
            player->health -= 10;
            printf("Гриб оказался ядовитым: -10 HP.\n");
        }
    } else {
        printf("Этот предмет нельзя использовать напрямую.\n");
        return;
    }

    if (player->health > player->max_health) {
        player->health = player->max_health;
    }
    if (player->stamina > player->max_stamina) {
        player->stamina = player->max_stamina;
    }
    if (player->health < 0) {
        player->health = 0;
    }

    player->inventory[index] = ITEM_EMPTY;
    printf("Использован предмет: %s.\n", item_names[item_id]);
}

void write_diary() {
    if (player == NULL) { printf("Нет персонажа.\n"); return; }
    FILE *file = fopen("diary.txt", "a");
    if (!file) { printf("Ошибка файла.\n"); return; }

    time_t now = time(NULL);
    struct tm *local = localtime(&now);
    char timestamp[64] = "unknown";
    if(local) strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", local);

    fprintf(file, "--- Запись в дневнике ---\n");
    fprintf(file, "Герой: %s\n", player->name);
    fprintf(file, "Игровое время: Day %d, %02d:00\n", current_day, current_hour);
    fprintf(file, "Настоящее время: %s\n", timestamp);
    fprintf(file, "Золото: %d, HP: %d/%d\n", player->gold, player->health, player->max_health);
    fprintf(file, "Инвентарь:\n");
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        int id = player->inventory[i];
        if(id != 0) fprintf(file, "  Slot %d: %s\n", i, item_names[id]);
    }
    fprintf(file, "-------------------\n");
    fclose(file);
    printf("Запись в дневник сохранена.\n");
}

void append_adventure_diary(
    int day,
    int depth,
    int resources_collected,
    int monsters_defeated,
    int emergency
) {
    FILE *file = fopen("diary.txt", "a");

    if (file == NULL) {
        printf("Не удалось записать отчёт о походе в diary.txt.\n");
        return;
    }

    fprintf(file, "--- Отчёт о походе ---\n");
    fprintf(file, "День завершения: %d\n", day);
    fprintf(file, "Этаж завершения: %d\n", depth);
    fprintf(file, "Добыто предметов: %d\n", resources_collected);
    fprintf(file, "Побеждено монстров: %d\n", monsters_defeated);
    fprintf(file, "Причина завершения: %s\n",
            emergency ? "обморок / экстренная эвакуация" : "возвращение домой");
    fprintf(file, "----------------------\n");

    fclose(file);
}

void count_resources() {
    FILE *input = fopen("input.txt", "r");
    if (!input) { printf("input.txt не найден.\n"); return; }
    
    char names[MAX_ITEMS][MAX_NAME_LEN];
    int totals[MAX_ITEMS] = {0};
    int count = 0;
    char name[MAX_NAME_LEN];
    int quantity;

    while (fscanf(input, "%63s %d", name, &quantity) == 2) {
        int index;
        for (index = 0; index < count; index++) {
            if (strcmp(names[index], name) == 0) break;
        }
        if (index == count) {
            if (count >= MAX_ITEMS) break;
            strcpy(names[count], name);
            totals[count] = 0;
            count++;
        }
        totals[index] += quantity;
    }
    fclose(input);

    FILE *output = fopen("output.txt", "w");
    if (!output) { printf("Ошибка вывода.\n"); return; }
    
    printf("--- Ресурсы ---\n");
    for (int i = 0; i < count; i++) {
        printf("%s: %d шт.\n", names[i], totals[i]);
        fprintf(output, "%s: %d шт.\n", names[i], totals[i]);
    }
    fclose(output);
    printf("Сохранено в output.txt.\n");
}
