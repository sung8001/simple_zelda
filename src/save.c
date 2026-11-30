#include "../include/game.h"
#include "../include/ui.h"

int cur_slot = 1;

void save_game(const Player *p, int slot) {
    if (!p) return;
    mkdir("saves", 0755);
    if (slot < 1 || slot > 3) slot = cur_slot;
    if (slot < 1 || slot > 3) slot = 1;
    cur_slot = slot;

    char path[64];
    snprintf(path, sizeof(path), "saves/zelda_slot%d.bin", slot);

    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return;

    if (write(fd, p, sizeof(Player)) != (ssize_t)sizeof(Player)) {
        close(fd);
        unlink(path);
        return;
    }
    close(fd);
}

int load_game(Player *p, int slot) {
    if (!p || slot < 1 || slot > 3) return 0;

    char path[64];
    snprintf(path, sizeof(path), "saves/zelda_slot%d.bin", slot);

    struct stat st;
    if (stat(path, &st) != 0 || st.st_size != (off_t)sizeof(Player)) {
        return 0;
    }

    int fd = open(path, O_RDONLY);
    if (fd < 0) return 0;

    ssize_t n = read(fd, p, sizeof(Player));
    close(fd);
    if (n != (ssize_t)sizeof(Player)) return 0;

    cur_slot = slot;
    return 1;
}

void init_new_game(Player *p) {
    DIR *d = opendir("saves");
    if (!d) mkdir("saves", 0755);
    else closedir(d);

    int slot = 1;
    struct stat st;
    for (int i = 1; i <= 3; i++) {
        char path[64];
        snprintf(path, sizeof(path), "saves/zelda_slot%d.bin", i);
        if (stat(path, &st) != 0) {
            slot = i;
            break;
        }
    }
    cur_slot = slot;

    memset(p, 0, sizeof(Player));
    strcpy(p->name, "Link");
    p->x = 5;
    p->y = 0;
    p->hp = 100;
    p->max_hp = 100;
    p->atk = 25;
    p->potions = 3;
    p->move_range = 1;
}

int select_save_slot(Player *p) {
    DIR *d = opendir("saves");
    if (!d) mkdir("saves", 0755);
    else closedir(d);

    int sel = 0;

    while (1) {
        clear();
        box(stdscr, 0, 0);

        const char *title = "세이브 파일 선택";
        int y = center_y(9);

        attron(COLOR_PAIR(4) | A_BOLD);
        mvprintw(y, center_x(title), "%s", title);
        attroff(COLOR_PAIR(4) | A_BOLD);

        for (int i = 0; i < 3; i++) {
            int num = i + 1;
            char path[64], label[64];
            struct stat st;
            snprintf(path, sizeof(path), "saves/zelda_slot%d.bin", num);

            if (stat(path, &st) == 0 && st.st_size == (off_t)sizeof(Player)) {
                snprintf(label, sizeof(label), "[%d] 세이브 데이터 %d", num, num);
            } else {
                snprintf(label, sizeof(label), "[%d] 비어있음", num);
            }

            int ry = y + 2 + i;
            if (i == sel) {
                char buf[80];
                snprintf(buf, sizeof(buf), "➤ %s", label);
                attron(COLOR_PAIR(4) | A_REVERSE | A_BOLD);
                mvprintw(ry, center_x(buf), "%s", buf);
                attroff(COLOR_PAIR(4) | A_REVERSE | A_BOLD);
            } else {
                attron(COLOR_PAIR(6));
                mvprintw(ry, center_x(label), "%s", label);
                attroff(COLOR_PAIR(6));
            }
        }

        const char *guide = "뒤로: ESC";
        mvprintw(y + 7, center_x(guide), "%s", guide);
        refresh();

        int ch = getch();
        if (ch == 27) return -1;
        else if (ch == KEY_UP || ch == 'w' || ch == 'W') sel = (sel - 1 + 3) % 3;
        else if (ch == KEY_DOWN || ch == 's' || ch == 'S') sel = (sel + 1) % 3;
        else if (ch == '\n' || ch == '\r' || ch == ' ') {
            if (load_game(p, sel + 1)) return 1;
            print_dialog("시스템", "비어있는 슬롯입니다.");
        }
    }
}