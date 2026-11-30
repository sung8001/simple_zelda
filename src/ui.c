#include "../include/game.h"
#include "../include/ui.h"
#include <wchar.h>
#include <locale.h>

WINDOW *map_win = NULL;
static int boss_blink = 0;
void toggle_boss_blink(void) { boss_blink = !boss_blink; }

int get_str_width(const char *str) {
    mbstate_t ps;
    memset(&ps, 0, sizeof(ps));
    wchar_t wc;
    size_t len;
    int width = 0;
    const char *p = str;
    while ((len = mbrtowc(&wc, p, MB_CUR_MAX, &ps)) > 0 && len != (size_t)-1 && len != (size_t)-2) {
        int w = wcwidth(wc);
        width += (w > 0 ? w : 1);
        p += len;
    }
    return width;
}

int center_x(const char *text) {
    int col = getmaxx(stdscr);
    int x = (col - get_str_width(text)) / 2;
    return (x > 2) ? x : 2;
}

int center_y(int lines) {
    int row = getmaxy(stdscr);
    return (row - lines) / 2;
}

void init_ui(void) {
    if (setlocale(LC_ALL, "C.UTF-8") == NULL) {
        if (setlocale(LC_ALL, "en_US.UTF-8") == NULL) {
            setlocale(LC_ALL, "");
        }
    }
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);

    if (has_colors()) {
        start_color();
        init_pair(1, COLOR_CYAN, COLOR_BLACK);
        init_pair(2, COLOR_RED, COLOR_BLACK);
        init_pair(3, COLOR_BLUE, COLOR_BLACK);
        init_pair(4, COLOR_YELLOW, COLOR_BLACK);
        init_pair(5, COLOR_MAGENTA, COLOR_BLACK);
        init_pair(6, COLOR_WHITE, COLOR_BLACK);
    }
}

void clear_screen(void) {
    clear();
    refresh();
}

static void draw_title_bg(void) {
    int my, mx;
    getmaxyx(stdscr, my, mx);

    attron(COLOR_PAIR(1));
    mvprintw(2, 4, "✦");
    mvprintw(3, mx - 5, "✧");
    mvprintw(6, 6, "·");
    mvprintw(7, mx - 8, "✦");
    mvprintw(12, 5, "✧");
    mvprintw(14, mx - 6, "·");
    mvprintw(17, 8, "✦");
    mvprintw(18, mx - 9, "✧");
    attroff(COLOR_PAIR(1));

    attron(COLOR_PAIR(6) | A_BOLD);
    const char *footer = "System Programming 001 Team 9 - 정우성 방민종";
    mvprintw(my - 2, center_x(footer), "%s", footer);
    attroff(COLOR_PAIR(6) | A_BOLD);
}

int show_title(void) {
    const char *top = "T H E   L E G E N D   O F";
    const char *logo[] = {
        "████████╗ ███████╗ ██╗      ██████╗    █████╗ ",
        "╚════███║ ██╔════╝ ██║      ██╔══██╗  ██╔══██╗",
        "   ███╔═╝ █████╗   ██║      ██║  ██║  ███████║",
        " ███╔═╝   ██╔══╝   ██║      ██║  ██║  ██╔══██║",
        "████████╗ ███████╗ ███████╗ ██████╔╝  ██║  ██║",
        "╚═══════╝ ╚══════╝ ╚══════╝ ╚═════╝   ╚═╝  ╚═╝"
    };
    int logo_cnt = sizeof(logo) / sizeof(logo[0]);
    const char *sub = "근데 이제 쓸모없는 것을 너무 줄인";
    const char *line = "──────────────────────────────────────────────────";
    const char *menus[] = { "처음부터", "이어하기", "게임 방법", "명예의 전당", "종료" };
    int menu_cnt = 5;
    int sel = 0;

    while (1) {
        clear();
        box(stdscr, 0, 0);

        attron(COLOR_PAIR(4) | A_BOLD);
        mvprintw(2, center_x(top), "%s", top);
        int bx = center_x(logo[0]);
        for (int i = 0; i < logo_cnt; i++) {
            mvprintw(i + 4, bx, "%s", logo[i]);
        }
        attroff(COLOR_PAIR(4) | A_BOLD);

        attron(COLOR_PAIR(1));
        mvprintw(11, center_x(line), "%s", line);
        mvprintw(12, center_x(sub), "%s", sub);
        mvprintw(13, center_x(line), "%s", line);
        attroff(COLOR_PAIR(1));

        draw_title_bg();

        int bw = 24;
        int box_x = (getmaxx(stdscr) - bw) / 2;
        int box_y = 15;

        attron(COLOR_PAIR(6));
        mvprintw(box_y, box_x, "╭──────────────────────╮");
        for (int i = 0; i < menu_cnt; i++) {
            mvprintw(box_y + 1 + i, box_x, "│                      │");
        }
        mvprintw(box_y + 1 + menu_cnt, box_x, "╰──────────────────────╯");
        attroff(COLOR_PAIR(6));

        for (int i = 0; i < menu_cnt; i++) {
            int ry = box_y + 1 + i;
            if (i == sel) {
                attron(COLOR_PAIR(4) | A_REVERSE | A_BOLD);
                mvprintw(ry, box_x + 2, "  ➤ %-16s", menus[i]);
                attroff(COLOR_PAIR(4) | A_REVERSE | A_BOLD);
            } else {
                attron(COLOR_PAIR(6));
                mvprintw(ry, box_x + 2, "    %-16s", menus[i]);
                attroff(COLOR_PAIR(6));
            }
        }
        refresh();

        int ch = getch();
        if (ch == KEY_UP || ch == 'w' || ch == 'W') sel = (sel - 1 + menu_cnt) % menu_cnt;
        else if (ch == KEY_DOWN || ch == 's' || ch == 'S') sel = (sel + 1) % menu_cnt;
        else if (ch == '\n' || ch == ' ') return sel;
    }
}

void show_help(void) {
    const char *lines[] = {
        "조작법",
        "WASD : 이동  |  E : 상태창  |  ESC : 메뉴",
        "",
        "게임 방법",
        "하이랄 성 재앙 가논 처치"
    };
    int cnt = sizeof(lines) / sizeof(lines[0]);
    int sy = center_y(cnt + 4);
    if (sy < 2) sy = 2;

    clear();
    box(stdscr, 0, 0);

    for (int i = 0; i < cnt; i++) {
        if (lines[i][0] == '\0') continue;
        if (i == 0 || i == 3) {
            attron(COLOR_PAIR(4) | A_BOLD);
            mvprintw(sy + i, center_x(lines[i]), "%s", lines[i]);
            attroff(COLOR_PAIR(4) | A_BOLD);
        } else {
            mvprintw(sy + i, center_x(lines[i]), "%s", lines[i]);
        }
    }

    const char *msg = "[ 아무 키나 눌러 돌아가기 ]";
    attron(COLOR_PAIR(1) | A_BOLD);
    mvprintw(sy + cnt + 2, center_x(msg), "%s", msg);
    attroff(COLOR_PAIR(1) | A_BOLD);

    refresh();
    getch();
}

void input_name(char *out, size_t max_len) {
    int my, mx;
    getmaxyx(stdscr, my, mx);
    WINDOW *w = newwin(6, 46, (my - 6) / 2, (mx - 46) / 2);
    keypad(w, TRUE);
    curs_set(1);

    char buf[NAME_MAX_LEN] = {0};
    size_t len = 0;

    while (1) {
        wclear(w);
        box(w, 0, 0);
        mvwprintw(w, 1, 3, "이름");
        mvwprintw(w, 3, 3, "> %s_", buf);
        wrefresh(w);

        int ch = wgetch(w);
        if (ch == '\n' || ch == '\r') break;
        else if ((ch == KEY_BACKSPACE || ch == 127 || ch == '\b') && len > 0) {
            buf[--len] = '\0';
        } else if (ch >= 33 && ch <= 126 && len + 1 < max_len) {
            buf[len++] = (char)ch;
            buf[len] = '\0';
        }
    }

    curs_set(0);
    delwin(w);

    if (len == 0) strncpy(out, "Link", max_len - 1);
    else strncpy(out, buf, max_len - 1);
    out[max_len - 1] = '\0';
}

int ask_yes_no(const char *speaker, const char *msg) {
    int my, mx;
    getmaxyx(stdscr, my, mx);
    int w = 62, h = 6;
    WINDOW *dlg = newwin(h, w, (my - h) / 2, (mx - w) / 2);
    keypad(dlg, TRUE);

    char spk[64];
    if (strcmp(speaker, "!") == 0) snprintf(spk, sizeof(spk), "[ ! ]");
    else snprintf(spk, sizeof(spk), "[ %s ]", speaker);

    const char *choices = (strstr(msg, "마스터소드") != NULL)
        ? "[ Y: 뽑기 ]   [ N: 두기 ]"
        : "[ Y: 진입 ]   [ N: 취소 ]";

    int msg_x = (w - get_str_width(msg)) / 2;
    if (msg_x < 2) msg_x = 2;
    int ch_x = (w - get_str_width(choices)) / 2;
    if (ch_x < 2) ch_x = 2;

    wclear(dlg);
    box(dlg, 0, 0);
    wattron(dlg, COLOR_PAIR(4) | A_BOLD);
    mvwprintw(dlg, 1, 2, "%s", spk);
    wattroff(dlg, COLOR_PAIR(4) | A_BOLD);
    mvwprintw(dlg, 2, msg_x, "%s", msg);
    wattron(dlg, COLOR_PAIR(4) | A_BOLD);
    mvwprintw(dlg, 4, ch_x, "%s", choices);
    wattroff(dlg, COLOR_PAIR(4) | A_BOLD);
    wrefresh(dlg);

    while (1) {
        int ch = wgetch(dlg);
        if (ch == 'y' || ch == 'Y' || ch == '\n' || ch == '\r') {
            delwin(dlg);
            return 1;
        } else if (ch == 'n' || ch == 'N' || ch == 27) {
            delwin(dlg);
            return 0;
        }
    }
}

static const char *get_area_name(int r, int c) {
    if (r >= 4 && r <= 6 && c >= 4 && c <= 6) return "하이랄 성";
    if ((c == 7 && r >= 2 && r <= 3) || (r == 3 && c == 8) || (c == 8 && r >= 4 && r <= 6)) return "미로의 숲";
    if (r <= 2 && c <= 2) return "겔드 사막";
    if (r <= 2 && c >= 4 && c <= 6) return "시작의 대지";
    if (r <= 2 && c >= 7 && c <= 10) return "리토의 마을";
    if (r >= 8 && r <= 10 && c <= 2) return "조라의 마을";
    if (r >= 8 && r <= 10 && c >= 8 && c <= 10) return "데스마운틴";
    return "하이랄 대지";
}

void draw_map(const Player *p) {
    int sy, sx;
    getmaxyx(stdscr, sy, sx);

    static int prev_y = -1, prev_x = -1;
    if (!map_win || prev_y != sy || prev_x != sx) {
        if (map_win) delwin(map_win);
        clear();
        refresh();
        map_win = newwin(sy - 2, sx - 4, 1, 2);
        prev_y = sy;
        prev_x = sx;
    }

    werase(map_win);
    touchwin(map_win);
    box(map_win, 0, 0);

    const char *area = get_area_name(p->y, p->x);
    mvwprintw(map_win, 0, 2, " [ %s ] HP:%d/%d | ATK:%d | 포션:%d | %d점 ",
              area, p->hp, p->max_hp, p->atk, p->potions, p->score);

    int wh, ww;
    getmaxyx(map_win, wh, ww);

    int r_step = (wh - 4) / 10;
    if (r_step < 1) r_step = 1;
    int c_step = (ww - 16) / 10;
    if (c_step < 3) c_step = 3;

    int gh = 10 * r_step + 1;
    int gw = 10 * c_step + 2;
    int start_y = (wh - gh) / 2;
    if (start_y < 2) start_y = 2;
    int start_x = (ww - gw) / 2;
    if (start_x < 4) start_x = 4;

    for (int r = 0; r < BOARD_SIZE; r++) {
        for (int c = 0; c < BOARD_SIZE; c++) {
            int dy = start_y + r * r_step;
            int dx = start_x + c * c_step;

            if (r == p->y && c == p->x) {
                mvwprintw(map_win, dy, dx, "🦸");
                continue;
            }

            if (r == 0 && c == 0) {
                mvwprintw(map_win, dy, dx, p->boss_clear[0] ? "💀" : (boss_blink ? "✨" : "⚡"));
                continue;
            }
            if (r == 10 && c == 0) {
                mvwprintw(map_win, dy, dx, p->boss_clear[1] ? "💀" : (boss_blink ? "✨" : "💧"));
                continue;
            }
            if (r == 10 && c == 10) {
                mvwprintw(map_win, dy, dx, p->boss_clear[2] ? "💀" : (boss_blink ? "✨" : "🔥"));
                continue;
            }
            if (r == 0 && c == 10) {
                mvwprintw(map_win, dy, dx, p->boss_clear[3] ? "💀" : (boss_blink ? "✨" : "🌀"));
                continue;
            }
            if (r == 6 && c == 8 && !p->has_master_sword) {
                mvwprintw(map_win, dy, dx, "🗡️");
                continue;
            }
            if (r == 5 && c == 5) {
                mvwprintw(map_win, dy, dx, "🏰");
                continue;
            }

            if (r <= 2 && c <= 2) {
                if (r == 0 && c == 2) mvwprintw(map_win, dy, dx, "🌴");
                else if (r == 2 && c == 1) mvwprintw(map_win, dy, dx, "🌵");
                else mvwprintw(map_win, dy, dx, "🟨");
                continue;
            }
            if (r <= 2 && c >= 4 && c <= 6) {
                if (r == 0 && c == 6) mvwprintw(map_win, dy, dx, "🌲");
                else if (r == 1 && c == 5) mvwprintw(map_win, dy, dx, "🏡");
                else mvwprintw(map_win, dy, dx, "🌿");
                continue;
            }
            if (r <= 2 && c >= 8 && c <= 10) {
                if (r == 0 && c == 9) mvwprintw(map_win, dy, dx, "☁️");
                else if (r == 1 && c == 9) mvwprintw(map_win, dy, dx, "🪶");
                else if (r == 2 && c == 10) mvwprintw(map_win, dy, dx, "☁️");
                else mvwprintw(map_win, dy, dx, "💨");
                continue;
            }
            if (r >= 8 && r <= 10 && c <= 2) {
                if (r == 8 && c == 1) mvwprintw(map_win, dy, dx, "🐚");
                else if (r == 9 && c == 1) mvwprintw(map_win, dy, dx, "⛲");
                else mvwprintw(map_win, dy, dx, "🌊");
                continue;
            }
            if (r >= 8 && r <= 10 && c >= 8 && c <= 10) {
                if (r == 8 && c == 8) mvwprintw(map_win, dy, dx, "🌋");
                else mvwprintw(map_win, dy, dx, "🪨");
                continue;
            }
            if (r >= 4 && r <= 6 && c >= 4 && c <= 6) {
                if (r == 5 && (c == 4 || c == 6)) mvwprintw(map_win, dy, dx, "🟥");
                else mvwprintw(map_win, dy, dx, "🏛");
                continue;
            }

            if (r == 3 && c == 5) { mvwprintw(map_win, dy, dx, "🌿"); continue; }
            if (r == 0 && c == 3) { mvwprintw(map_win, dy, dx, "🟨"); continue; }
            if (r == 0 && (c == 7 || c == 8 || c == 9)) {
                mvwprintw(map_win, dy, dx, (c == 8) ? "☁️" : "💨");
                continue;
            }
            if (c == 0 && r >= 3 && r <= 7) {
                mvwprintw(map_win, dy, dx, (r <= 5) ? "🟨" : "🌊");
                continue;
            }
            if (r == 10 && c >= 3 && c <= 7) {
                mvwprintw(map_win, dy, dx, (c <= 5) ? "🌊" : "🪨");
                continue;
            }
            if (c == 10 && r >= 3 && r <= 7) {
                mvwprintw(map_win, dy, dx, (r <= 5) ? "💨" : "🪨");
                continue;
            }

            mvwprintw(map_win, dy, dx, "  ");
        }
    }

    wrefresh(map_win);
}

int show_pause_menu(void) {
    const char *items[] = { "계속하기", "저장하기", "메인 메뉴로", "게임 종료" };
    int cnt = 4, sel = 0, sy, sx;
    getmaxyx(stdscr, sy, sx);
    WINDOW *w = newwin(12, 34, (sy - 12) / 2, (sx - 34) / 2);
    keypad(w, TRUE);

    while (1) {
        werase(w);
        box(w, 0, 0);
        mvwprintw(w, 1, 11, "[ 일시 정지 ]");
        for (int i = 0; i < cnt; i++) {
            if (i == sel) wattron(w, A_REVERSE | A_BOLD);
            mvwprintw(w, 3 + i * 2, 10, " %s ", items[i]);
            if (i == sel) wattroff(w, A_REVERSE | A_BOLD);
        }
        wrefresh(w);

        int ch = wgetch(w);
        if (ch == KEY_UP || ch == 'w' || ch == 'W') sel = (sel - 1 + cnt) % cnt;
        else if (ch == KEY_DOWN || ch == 's' || ch == 'S') sel = (sel + 1) % cnt;
        else if (ch == 27) { delwin(w); return 0; }
        else if (ch == 10 || ch == 13 || ch == KEY_ENTER) { delwin(w); return sel; }
    }
}

void show_status(const Player *p) {
    int my, mx;
    getmaxyx(stdscr, my, mx);
    WINDOW *w = newwin(16, 48, (my - 16) / 2, (mx - 48) / 2);
    keypad(w, TRUE);

    wclear(w);
    box(w, 0, 0);
    mvwprintw(w, 1, (48 - get_str_width("상태창")) / 2, "상태창");
    mvwprintw(w, 2, 2, "────────────────────────────────────────────");

    mvwprintw(w, 4, 4, "이름: %s  |  HP: %d/%d  |  ATK: %d", p->name, p->hp, p->max_hp, p->atk);
    mvwprintw(w, 5, 4, "무기: %s", p->has_master_sword ? "마스터소드" : "목검");

    mvwprintw(w, 7, 4, "⚡ 우르보사의 증표 : %s", p->token_urbosa ? "O" : "X");
    mvwprintw(w, 8, 4, "💧 미파의 증표     : %s", p->token_mipha ? "O" : "X");
    mvwprintw(w, 9, 4, "🔥 다르케르의 증표 : %s", p->token_daruk ? "O" : "X");
    mvwprintw(w, 10, 4, "🌪️ 리발의 증표     : %s", p->token_revali ? "O" : "X");

    mvwprintw(w, 12, 4, "최대 콤보: %d  |  점수: %d점", p->max_combo, p->score);
    mvwprintw(w, 14, (48 - get_str_width("닫기 : E")) / 2, "닫기 : E");
    wrefresh(w);

    while (1) {
        int ch = wgetch(w);
        if (ch == 'e' || ch == 'E' || ch == 27) break;
    }
    delwin(w);
    clear();
    refresh();
}

void print_dialog(const char *speaker, const char *msg) {
    int my, mx;
    getmaxyx(stdscr, my, mx);
    int w = 54, h = 7;
    WINDOW *dlg = newwin(h, w, (my - h) / 2, (mx - w) / 2);
    wtimeout(dlg, 400);

    char spk[64];
    snprintf(spk, sizeof(spk), "[ %s ]", speaker);

    int blink = 1;
    while (1) {
        wclear(dlg);
        box(dlg, 0, 0);

        wattron(dlg, COLOR_PAIR(4) | A_BOLD);
        mvwprintw(dlg, 1, 3, "%s", spk);
        wattroff(dlg, COLOR_PAIR(4) | A_BOLD);

        wattron(dlg, A_BOLD);
        mvwprintw(dlg, 3, (w - get_str_width(msg)) / 2, "%s", msg);
        wattroff(dlg, A_BOLD);

        if (blink) {
            wattron(dlg, COLOR_PAIR(4) | A_BOLD);
            mvwprintw(dlg, 5, w - 4, "▼");
            wattroff(dlg, COLOR_PAIR(4) | A_BOLD);
        }

        wrefresh(dlg);

        int ch = wgetch(dlg);
        if (ch == '\n' || ch == '\r' || ch == ' ') break;
        blink = !blink;
    }

    delwin(dlg);
}

void close_ui(void) {
    if (map_win) delwin(map_win);
    endwin();
}