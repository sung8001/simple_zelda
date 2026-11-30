#include "../include/game.h"
#include "../include/ui.h"
#include "../include/net.h"

extern int move_player(Player *p, int key);
extern void start_boss_battle(Player *p, int idx);
extern void try_master_sword(Player *p);
extern void start_ganon_battle(Player *p);
extern int cur_slot;
extern void init_new_game(Player *p);
extern int select_save_slot(Player *p);
extern void save_game(const Player *p, int slot);
extern void toggle_boss_blink(void);

static Player player;
static char srv_ip[64] = {0};
static int srv_port = 0;

static volatile sig_atomic_t sigint_flag = 0;
int battle_exit_code = 0;

void on_sigint(int sig) {
    (void)sig;
    sigint_flag = 1;
}

static int cmp_local_rank(const void *a, const void *b) {
    const RankData *ra = (const RankData *)a;
    const RankData *rb = (const RankData *)b;
    if (rb->score != ra->score) return (rb->score > ra->score) ? 1 : -1;
    if (ra->clear_time != rb->clear_time) return (ra->clear_time > rb->clear_time) ? 1 : -1;
    return 0;
}

static void get_rank_str(int rank, char *buf, size_t sz) {
    if (rank == 1) snprintf(buf, sz, "1st");
    else if (rank == 2) snprintf(buf, sz, "2nd");
    else if (rank == 3) snprintf(buf, sz, "3rd");
    else snprintf(buf, sz, "%d", rank);
}

static void draw_hall_of_fame(const RankData *list, int cnt, int total, int my_rank, const Player *p, int is_clear) {
    clear();
    box(stdscr, 0, 0);

    const char *title = "🏆 명예의 전당 🏆";
    attron(COLOR_PAIR(4) | A_BOLD);
    mvprintw(2, center_x(title), "%s", title);
    attroff(COLOR_PAIR(4) | A_BOLD);

    int tx = (COLS - 56) / 2;
    if (tx < 2) tx = 2;

    mvprintw(4, tx, "순위     이름                 점수         클리어타임");
    mvprintw(5, tx, "────────────────────────────────────────────────────────");

    int n = (cnt < MAX_RANK_SHOW) ? cnt : MAX_RANK_SHOW;
    for (int i = 0; i < n; i++) {
        char rbuf[16];
        get_rank_str(i + 1, rbuf, sizeof(rbuf));
        mvprintw(6 + i, tx, "%-6s   %-16s   %7d점      %6.2f초",
                 rbuf, list[i].name, list[i].score, list[i].clear_time);
    }
    if (n == 0) {
        const char *empty = "아직 등록된 클리어 기록이 없습니다.";
        mvprintw(7, center_x(empty), "%s", empty);
    }

    if (is_clear && p != NULL) {
        char l1[128], l2[128], l3[160];
        snprintf(l1, sizeof(l1), "========================================================");
        snprintf(l2, sizeof(l2), "[ 내 기록 ]  순위: %d / 전체 %d명", my_rank, total);
        snprintf(l3, sizeof(l3), "점수: %d점   |   클리어 타임: %.2f초   |   남은 HP: %d",
                 p->score, p->clear_time, p->hp);

        attron(COLOR_PAIR(1) | A_BOLD);
        mvprintw(17, center_x(l1), "%s", l1);
        mvprintw(18, center_x(l2), "%s", l2);
        mvprintw(19, center_x(l3), "%s", l3);
        mvprintw(20, center_x(l1), "%s", l1);
        attroff(COLOR_PAIR(1) | A_BOLD);
    }

    const char *exit_msg = "[ 아무 키나 눌러 돌아가기 ]";
    attron(COLOR_PAIR(1) | A_BOLD);
    mvprintw(22, center_x(exit_msg), "%s", exit_msg);
    attroff(COLOR_PAIR(1) | A_BOLD);

    refresh();
    getch();
}

static void show_local_rank(const Player *p, int is_clear) {
    mkdir("saves", 0755);
    RankData list[MAX_RECORDS];
    int cnt = 0;

    int fd = open("saves/local_hall_of_fame.bin", O_RDONLY);
    if (fd >= 0) {
        ssize_t n = read(fd, list, sizeof(list));
        if (n > 0) cnt = (int)(n / sizeof(RankData));
        close(fd);
    }

    int my_rank = -1;
    if (is_clear && p != NULL) {
        RankData me;
        memset(&me, 0, sizeof(RankData));
        strncpy(me.name, p->name, NAME_MAX_LEN - 1);
        me.score = p->score;
        me.clear_time = p->clear_time;
        me.remain_hp = p->hp;

        if (cnt < MAX_RECORDS) list[cnt++] = me;
        else list[MAX_RECORDS - 1] = me;

        qsort(list, cnt, sizeof(RankData), cmp_local_rank);

        fd = open("saves/local_hall_of_fame.bin", O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd >= 0) {
            write(fd, list, sizeof(RankData) * cnt);
            close(fd);
        }

        for (int i = 0; i < cnt; i++) {
            if (strcmp(list[i].name, me.name) == 0 &&
                list[i].score == me.score &&
                list[i].clear_time == me.clear_time) {
                my_rank = i + 1;
                break;
            }
        }
    }

    draw_hall_of_fame(list, cnt, cnt, my_rank, p, is_clear);
}

static ssize_t read_full(int sock, void *buf, size_t len) {
    size_t got = 0;
    char *ptr = (char *)buf;
    while (got < len) {
        ssize_t n = recv(sock, ptr + got, len - got, 0);
        if (n <= 0) return n;
        got += (size_t)n;
    }
    return (ssize_t)got;
}

static void open_hall_of_fame(const Player *p, int is_clear) {
    if (srv_port <= 0) {
        show_local_rank(p, is_clear);
        return;
    }

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        show_local_rank(p, is_clear);
        return;
    }

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(srv_port);
    addr.sin_addr.s_addr = inet_addr(srv_ip);

    if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        close(sock);
        show_local_rank(p, is_clear);
        return;
    }

    RankResponse res;
    if (is_clear && p != NULL) {
        RankRequest req;
        memset(&req, 0, sizeof(req));
        req.cmd = SAVE_RECORD;
        strncpy(req.name, p->name, NAME_MAX_LEN - 1);
        req.score = p->score;
        req.clear_time = p->clear_time;
        req.remain_hp = p->hp;
        send(sock, &req, sizeof(req), 0);
    } else {
        PacketCmd cmd = REQ_RANK;
        send(sock, &cmd, sizeof(cmd), 0);
    }

    ssize_t rlen = read_full(sock, &res, sizeof(res));
    close(sock);

    if (rlen <= 0) {
        show_local_rank(p, is_clear);
        return;
    }

    draw_hall_of_fame(res.list, res.count, res.total, res.my_rank, p, is_clear);
}

int main(int argc, char *argv[]) {
    srand((unsigned int)time(NULL));
    signal(SIGINT, on_sigint);

    if (argc == 3) {
        strncpy(srv_ip, argv[1], sizeof(srv_ip) - 1);
        srv_port = atoi(argv[2]);
    }

    init_ui();

    while (1) {
        int menu = show_title();
        if (menu == 4) break;
        if (menu == 2) {
            show_help();
            continue;
        }
        if (menu == 3) {
            open_hall_of_fame(NULL, 0);
            continue;
        }

        int mode = 0;
        if (menu == 0) {
            init_new_game(&player);
            mode = 0;
        } else if (menu == 1) {
            mode = select_save_slot(&player);
            if (mode == -1) continue;
        }

        struct timeval start_tv, end_tv;
        gettimeofday(&start_tv, NULL);

        clear_screen();
        if (mode == 0) {
            input_name(player.name, NAME_MAX_LEN);
            save_game(&player, cur_slot);

            clear_screen();
            print_dialog("???", "용사...");
            print_dialog("???", "가논...");
            print_dialog("???", "처치");
            print_dialog("???", "가라");
        }

        int running = 1;
        while (running) {
            if (sigint_flag) {
                save_game(&player, cur_slot);
                close_ui();
                printf("\n[System] SIGINT 감지! 슬롯 %d 저장 후 종료합니다.\n", cur_slot);
                return 0;
            }
            if (player.hp <= 0) break;

            draw_map(&player);

            if (player.y == 6 && player.x == 8 && !player.has_master_sword) {
                try_master_sword(&player);
                if (player.hp <= 0) break;
                continue;
            }

            if (player.x == 0 && player.y == 0 && !player.boss_clear[0]) {
                battle_exit_code = 0;
                start_boss_battle(&player, 0);
                if (battle_exit_code == 2) { running = 0; continue; }
                if (battle_exit_code == 3) { close_ui(); return 0; }
                continue;
            } else if (player.x == 0 && player.y == 10 && !player.boss_clear[1]) {
                battle_exit_code = 0;
                start_boss_battle(&player, 1);
                if (battle_exit_code == 2) { running = 0; continue; }
                if (battle_exit_code == 3) { close_ui(); return 0; }
                continue;
            } else if (player.x == 10 && player.y == 10 && !player.boss_clear[2]) {
                battle_exit_code = 0;
                start_boss_battle(&player, 2);
                if (battle_exit_code == 2) { running = 0; continue; }
                if (battle_exit_code == 3) { close_ui(); return 0; }
                continue;
            } else if (player.x == 10 && player.y == 0 && !player.boss_clear[3]) {
                battle_exit_code = 0;
                start_boss_battle(&player, 3);
                if (battle_exit_code == 2) { running = 0; continue; }
                if (battle_exit_code == 3) { close_ui(); return 0; }
                continue;
            }

            if (player.x == 5 && player.y == 5 && !player.ganon_clear) {
                battle_exit_code = 0;
                start_ganon_battle(&player);
                if (battle_exit_code == 2) {
                    running = 0;
                    continue;
                } else if (battle_exit_code == 3) {
                    close_ui();
                    return 0;
                }
                if (player.ganon_clear) {
                    gettimeofday(&end_tv, NULL);
                    player.clear_time = (end_tv.tv_sec - start_tv.tv_sec) +
                                        (end_tv.tv_usec - start_tv.tv_usec) / 1000000.0;
                    open_hall_of_fame(&player, 1);
                    running = 0;
                }
                continue;
            }

            if (player.hp <= 0) break;

            static struct timeval last_blink = {0, 0};
            struct timeval now;
            gettimeofday(&now, NULL);
            long diff = (now.tv_sec - last_blink.tv_sec) * 1000L +
                        (now.tv_usec - last_blink.tv_usec) / 1000L;
            if (diff >= 450) {
                toggle_boss_blink();
                last_blink = now;
            }

            timeout(150);
            int key = getch();
            timeout(-1);
            if (key == ERR) continue;

            if (key == 27) {
                int m = show_pause_menu();
                if (m == 1) {
                    save_game(&player, cur_slot);
                    char msg[64];
                    snprintf(msg, sizeof(msg), "슬롯 %d에 현재 진행 상황을 저장했습니다.", cur_slot);
                    print_dialog("시스템", msg);
                } else if (m == 2) {
                    running = 0;
                } else if (m == 3) {
                    close_ui();
                    return 0;
                }
                continue;
            }

            if (key == 'e' || key == 'E') {
                show_status(&player);
                continue;
            }

            move_player(&player, key);
        }
    }

    close_ui();
    return 0;
}