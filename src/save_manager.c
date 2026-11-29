#include "../include/zelda_game.h"
#include "../include/zelda_ui.h"

int g_active_slot = 1;

void execute_binary_save(const HeroState *hero, int slot_index) {
    if (!hero) return;
    mkdir("saves", 0755);
    if (slot_index < 1 || slot_index > 3) slot_index = g_active_slot;
    if (slot_index < 1 || slot_index > 3) slot_index = 1;
    g_active_slot = slot_index;

    char path[64];
    snprintf(path, sizeof(path), "saves/zelda_slot%d.bin", slot_index);

    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return;

    if (write(fd, hero, sizeof(HeroState)) != (ssize_t)sizeof(HeroState)) {
        close(fd);
        unlink(path);
        return;
    }
    close(fd);
}

int execute_binary_load(HeroState *hero, int slot_index) {
    if (!hero || slot_index < 1 || slot_index > 3) return 0;

    char path[64];
    snprintf(path, sizeof(path), "saves/zelda_slot%d.bin", slot_index);

    struct stat st;
    if (stat(path, &st) != 0 || st.st_size != (off_t)sizeof(HeroState)) {
        return 0;
    }

    int fd = open(path, O_RDONLY);
    if (fd < 0) return 0;

    ssize_t nread = read(fd, hero, sizeof(HeroState));
    close(fd);
    if (nread != (ssize_t)sizeof(HeroState)) {
        return 0;
    }
    g_active_slot = slot_index;
    return 1;
}

void init_new_game_slot(HeroState *hero) {
    DIR *dir = opendir("saves");
    if (!dir) mkdir("saves", 0755);
    else closedir(dir);

    int assign = 1;
    struct stat st;
    for (int s = 1; s <= 3; s++) {
        char sp[64];
        snprintf(sp, sizeof(sp), "saves/zelda_slot%d.bin", s);
        if (stat(sp, &st) != 0) {
            assign = s;
            break;
        }
    }
    g_active_slot = assign;

    memset(hero, 0, sizeof(HeroState));
    strcpy(hero->hero_name, "Link");
    hero->pos_x = 5;
    hero->pos_y = 0;
    hero->current_hp = 100;
    hero->max_hp = 100;
    hero->attack_power = 25;
    hero->potion_inventory = 3;
    hero->move_range = 1;
}

int open_save_selection_menu(HeroState *hero) {
    DIR *dir = opendir("saves");
    if (!dir) mkdir("saves", 0755);
    else closedir(dir);

    int sel = 0; // 0 ~ 2 (슬롯 1 ~ 3)

    while (1) {
        clear();
        box(stdscr, 0, 0);

        const char *title = "세이브 파일 선택";
        int y = get_centered_y(9);

        attron(COLOR_PAIR(4) | A_BOLD);
        mvprintw(y, get_centered_x(title), "%s", title);
        attroff(COLOR_PAIR(4) | A_BOLD);

        for (int i = 0; i < 3; i++) {
            int slot_num = i + 1;
            char path[64];
            char label[64];
            struct stat st;
            snprintf(path, sizeof(path), "saves/zelda_slot%d.bin", slot_num);

            if (stat(path, &st) == 0 && st.st_size == (off_t)sizeof(HeroState)) {
                snprintf(label, sizeof(label), "[%d] 세이브 데이터 %d", slot_num, slot_num);
            } else {
                snprintf(label, sizeof(label), "[%d] 비어있음", slot_num);
            }

            int row_y = y + 2 + i;
            if (i == sel) {
                char sel_buf[80];
                snprintf(sel_buf, sizeof(sel_buf), "➤ %s", label);
                attron(COLOR_PAIR(4) | A_REVERSE | A_BOLD);
                mvprintw(row_y, get_centered_x(sel_buf), "%s", sel_buf);
                attroff(COLOR_PAIR(4) | A_REVERSE | A_BOLD);
            } else {
                attron(COLOR_PAIR(6));
                mvprintw(row_y, get_centered_x(label), "%s", label);
                attroff(COLOR_PAIR(6));
            }
        }

        const char *guide = "뒤로: ESC";
        mvprintw(y + 7, get_centered_x(guide), "%s", guide);
        refresh();

        int ch = getch();
        if (ch == 27) return -1;
        else if (ch == KEY_UP || ch == 'w' || ch == 'W') sel = (sel - 1 + 3) % 3;
        else if (ch == KEY_DOWN || ch == 's' || ch == 'S') sel = (sel + 1) % 3;
        else if (ch == '\n' || ch == '\r' || ch == ' ') {
            if (execute_binary_load(hero, sel + 1)) {
                return 1; // 선택 즉시 로드하여 게임 진입
            }
            print_dialog_text("시스템", "비어있는 슬롯입니다.");
        }
    }
}
