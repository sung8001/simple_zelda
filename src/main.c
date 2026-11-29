#include "../include/zelda_game.h"
#include "../include/zelda_ui.h"
#include "../include/zelda_net.h"

extern int process_hero_movement(HeroState *hero, int key_input);
extern void trigger_boss_encounter(HeroState *hero, int boss_idx);
extern void attempt_master_sword_trial(HeroState *hero);
extern void trigger_final_ganon_battle(HeroState *hero);
extern int g_active_slot;
extern void init_new_game_slot(HeroState *hero);
extern int open_save_selection_menu(HeroState *hero);
extern void execute_binary_save(const HeroState *hero, int slot_index);
extern void toggle_map_pulse(void);

static HeroState g_hero;
static char g_server_ip[64] = {0};
static int g_server_port = 0;

static volatile sig_atomic_t g_sigint_received = 0;

void handle_signal_interrupt(int sig) {
    (void)sig;
    g_sigint_received = 1;
}

static int compare_local_rank(const void *a, const void *b) {
    const RankEntry *ra = (const RankEntry *)a;
    const RankEntry *rb = (const RankEntry *)b;
    if (rb->score != ra->score) return (rb->score > ra->score) ? 1 : -1;
    if (ra->clear_time_sec != rb->clear_time_sec) return (ra->clear_time_sec > rb->clear_time_sec) ? 1 : -1;
    return 0;
}

static void format_rank_label(int rank, char *buf, size_t sz) {
    if (rank == 1) snprintf(buf, sz, "1st");
    else if (rank == 2) snprintf(buf, sz, "2nd");
    else if (rank == 3) snprintf(buf, sz, "3rd");
    else snprintf(buf, sz, "%d", rank);
}

static void render_hall_of_fame_ui(const RankEntry *entries, int count, int total_records, int my_rank, const HeroState *hero, int is_clear) {
    clear();
    box(stdscr, 0, 0);

    const char *title = "🏆 명예의 전당 🏆";
    attron(COLOR_PAIR(4) | A_BOLD);
    mvprintw(2, get_centered_x(title), "%s", title);
    attroff(COLOR_PAIR(4) | A_BOLD);

    /* 표 전체 가로폭 기준 중앙 X 좌표 계산 (표시 폭 약 56칸) */
    const int table_width = 56;
    int table_x = (COLS - table_width) / 2;
    if (table_x < 2) table_x = 2;

    mvprintw(4, table_x, "순위     이름                 점수         클리어타임");
    mvprintw(5, table_x, "────────────────────────────────────────────────────────");

    int show_n = (count < MAX_RANK_ENTRIES) ? count : MAX_RANK_ENTRIES;
    for (int i = 0; i < show_n; i++) {
        char rbuf[16];
        format_rank_label(i + 1, rbuf, sizeof(rbuf));
        mvprintw(6 + i, table_x, "%-6s   %-16s   %7d점      %6.2f초",
                 rbuf, entries[i].name, entries[i].score, entries[i].clear_time_sec);
    }
    if (show_n == 0) {
        const char *empty_msg = "아직 등록된 클리어 기록이 없습니다.";
        mvprintw(7, get_centered_x(empty_msg), "%s", empty_msg);
    }

    if (is_clear && hero != NULL) {
        char line_top[128];
        char line_title[128];
        char line_stats[160];
        snprintf(line_top, sizeof(line_top), "========================================================");
        snprintf(line_title, sizeof(line_title), "[ 내 기록 ]  순위: %d / 전체 %d명", my_rank, total_records);
        snprintf(line_stats, sizeof(line_stats), "점수: %d점   |   클리어 타임: %.2f초   |   남은 HP: %d",
                 hero->total_score, hero->clear_time_sec, hero->current_hp);

        attron(COLOR_PAIR(1) | A_BOLD);
        mvprintw(17, get_centered_x(line_top), "%s", line_top);
        mvprintw(18, get_centered_x(line_title), "%s", line_title);
        mvprintw(19, get_centered_x(line_stats), "%s", line_stats);
        mvprintw(20, get_centered_x(line_top), "%s", line_top);
        attroff(COLOR_PAIR(1) | A_BOLD);
    }

    const char *exit_msg = "[ 아무 키나 눌러 돌아가기 ]";
    attron(COLOR_PAIR(1) | A_BOLD);
    mvprintw(22, get_centered_x(exit_msg), "%s", exit_msg);
    attroff(COLOR_PAIR(1) | A_BOLD);

    refresh();
    getch();
}

static void record_and_show_local_hall_of_fame(const HeroState *hero, int is_clear) {
    mkdir("saves", 0755);
    RankEntry list[MAX_STORED_RECORDS];
    int count = 0;

    int fd = open("saves/local_hall_of_fame.bin", O_RDONLY);
    if (fd >= 0) {
        ssize_t bytes = read(fd, list, sizeof(list));
        if (bytes > 0) count = (int)(bytes / sizeof(RankEntry));
        close(fd);
    }

    int my_rank = -1;
    if (is_clear && hero != NULL) {
        RankEntry me;
        memset(&me, 0, sizeof(RankEntry));
        strncpy(me.name, hero->hero_name, MAX_NAME_LEN - 1);
        me.score = hero->total_score;
        me.clear_time_sec = hero->clear_time_sec;
        me.remaining_hp = hero->current_hp;

        if (count < MAX_STORED_RECORDS) list[count++] = me;
        else list[MAX_STORED_RECORDS - 1] = me;

        qsort(list, count, sizeof(RankEntry), compare_local_rank);

        fd = open("saves/local_hall_of_fame.bin", O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd >= 0) {
            if (write(fd, list, sizeof(RankEntry) * count) != (ssize_t)(sizeof(RankEntry) * count)) {
                close(fd);
                return;
            }
            close(fd);
        }

        for (int i = 0; i < count; i++) {
            if (strcmp(list[i].name, me.name) == 0 &&
                list[i].score == me.score &&
                list[i].clear_time_sec == me.clear_time_sec) {
                my_rank = i + 1;
                break;
            }
        }
    }

    render_hall_of_fame_ui(list, count, count, my_rank, hero, is_clear);
}

static ssize_t recv_all(int sock, void *buf, size_t len) {
    size_t total = 0;
    char *p = (char *)buf;
    while (total < len) {
        ssize_t n = recv(sock, p + total, len - total, 0);
        if (n <= 0) return n;
        total += (size_t)n;
    }
    return (ssize_t)total;
}

static void show_hall_of_fame_screen(const HeroState *hero, int is_clear) {
    if (g_server_port <= 0) {
        record_and_show_local_hall_of_fame(hero, is_clear);
        return;
    }

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        record_and_show_local_hall_of_fame(hero, is_clear);
        return;
    }

    struct sockaddr_in sa = {0};
    sa.sin_family = AF_INET;
    sa.sin_port = htons(g_server_port);
    sa.sin_addr.s_addr = inet_addr(g_server_ip);

    if (connect(sock, (struct sockaddr*)&sa, sizeof(sa)) < 0) {
        close(sock);
        record_and_show_local_hall_of_fame(hero, is_clear);
        return;
    }

    RankBoardPacket packet;
    if (is_clear && hero != NULL) {
        SubmitRecordPacket sub;
        memset(&sub, 0, sizeof(sub));
        sub.code = CMD_SAVE_RECORD;
        strncpy(sub.name, hero->hero_name, MAX_NAME_LEN - 1);
        sub.score = hero->total_score;
        sub.clear_time_sec = hero->clear_time_sec;
        sub.remaining_hp = hero->current_hp;
        send(sock, &sub, sizeof(sub), 0);
    } else {
        CommandCode code = CMD_REQ_RANK;
        send(sock, &code, sizeof(code), 0);
    }

    ssize_t rlen = recv_all(sock, &packet, sizeof(packet));
    close(sock);

    if (rlen <= 0) {
        record_and_show_local_hall_of_fame(hero, is_clear);
        return;
    }

    render_hall_of_fame_ui(packet.entries, packet.entry_count, packet.total_records, packet.my_rank, hero, is_clear);
}

int g_battle_abort_action = 0;

int main(int argc, char *argv[]) {
    srand((unsigned int)time(NULL));
    signal(SIGINT, handle_signal_interrupt);

    if (argc == 3) {
        strncpy(g_server_ip, argv[1], sizeof(g_server_ip) - 1);
        g_server_port = atoi(argv[2]);
    }

    init_zelda_ui();

    while (1) {
        int title_choice = show_title_screen();
        if (title_choice == 4) break;
        if (title_choice == 2) {
            show_how_to_play();
            continue;
        }
        if (title_choice == 3) {
            show_hall_of_fame_screen(NULL, 0);
            continue;
        }

        int slot_res = 0;
        if (title_choice == 0) {
            init_new_game_slot(&g_hero);
            slot_res = 0;
        } else if (title_choice == 1) {
            slot_res = open_save_selection_menu(&g_hero);
            if (slot_res == -1) continue;
        }

        struct timeval game_start_tv, game_end_tv;
        gettimeofday(&game_start_tv, NULL);

        clear_full_screen();
        if (slot_res == 0) {
            input_hero_name(g_hero.hero_name, MAX_NAME_LEN);
            execute_binary_save(&g_hero, g_active_slot);

            clear_full_screen();
            print_dialog_text("???", "용사...");
            print_dialog_text("???", "가논...");
            print_dialog_text("???", "처치");
            print_dialog_text("???", "가라");
        }

        int game_running = 1;
        int key;

        while (game_running) {
            if (g_sigint_received) {
                execute_binary_save(&g_hero, g_active_slot);
                shutdown_zelda_ui();
                printf("\n[System] SIGINT 감지! 슬롯 %d에 안전 저장 후 종료합니다.\n", g_active_slot);
                return 0;
            }
            if (g_hero.current_hp <= 0) break;

            render_dashboard(&g_hero);

            if (g_hero.pos_y == 6 && g_hero.pos_x == 8 && !g_hero.has_master_sword) {
                attempt_master_sword_trial(&g_hero);
                if (g_hero.current_hp <= 0) break;
                continue;
            }

            if (g_hero.pos_x == 0 && g_hero.pos_y == 0 && !g_hero.boss_slain[0]) {
                g_battle_abort_action = 0;
                trigger_boss_encounter(&g_hero, 0);
                if (g_battle_abort_action == 2) { game_running = 0; continue; }
                if (g_battle_abort_action == 3) { shutdown_zelda_ui(); return 0; }
                continue;
            } else if (g_hero.pos_x == 0 && g_hero.pos_y == 10 && !g_hero.boss_slain[1]) {
                g_battle_abort_action = 0;
                trigger_boss_encounter(&g_hero, 1);
                if (g_battle_abort_action == 2) { game_running = 0; continue; }
                if (g_battle_abort_action == 3) { shutdown_zelda_ui(); return 0; }
                continue;
            } else if (g_hero.pos_x == 10 && g_hero.pos_y == 10 && !g_hero.boss_slain[2]) {
                g_battle_abort_action = 0;
                trigger_boss_encounter(&g_hero, 2);
                if (g_battle_abort_action == 2) { game_running = 0; continue; }
                if (g_battle_abort_action == 3) { shutdown_zelda_ui(); return 0; }
                continue;
            } else if (g_hero.pos_x == 10 && g_hero.pos_y == 0 && !g_hero.boss_slain[3]) {
                g_battle_abort_action = 0;
                trigger_boss_encounter(&g_hero, 3);
                if (g_battle_abort_action == 2) {
                    game_running = 0;
                } else if (g_battle_abort_action == 3) {
                    shutdown_zelda_ui();
                    return 0;
                }
                continue;
            }

            if (g_hero.pos_x == 5 && g_hero.pos_y == 5 && !g_hero.ganon_defeated) {
                g_battle_abort_action = 0;
                trigger_final_ganon_battle(&g_hero);
                if (g_battle_abort_action == 2) {
                    game_running = 0;
                    continue;
                } else if (g_battle_abort_action == 3) {
                    shutdown_zelda_ui();
                    return 0;
                }
                if (g_hero.ganon_defeated) {
                    gettimeofday(&game_end_tv, NULL);
                    g_hero.clear_time_sec = (game_end_tv.tv_sec - game_start_tv.tv_sec) +
                                            (game_end_tv.tv_usec - game_start_tv.tv_usec) / 1000000.0;
                    show_hall_of_fame_screen(&g_hero, 1);
                    game_running = 0;
                }
                continue;
            }

            if (g_hero.current_hp <= 0) break;

            static struct timeval last_pulse_tv = {0, 0};
            struct timeval now_tv;
            gettimeofday(&now_tv, NULL);
            long elapsed_ms = (now_tv.tv_sec - last_pulse_tv.tv_sec) * 1000L +
                              (now_tv.tv_usec - last_pulse_tv.tv_usec) / 1000L;
            if (elapsed_ms >= 450) {
                toggle_map_pulse();
                last_pulse_tv = now_tv;
            }

            timeout(150);
            key = getch();
            timeout(-1);
            if (key == ERR) {
                continue;
            }

            if (key == 27) {
                int menu_sel = show_esc_menu();
                if (menu_sel == 1) {
                    execute_binary_save(&g_hero, g_active_slot);
                    char save_msg[64];
                    snprintf(save_msg, sizeof(save_msg), "슬롯 %d에 현재 진행 상황을 저장했습니다.", g_active_slot);
                    print_dialog_text("시스템", save_msg);
                } else if (menu_sel == 2) {
                    game_running = 0;
                } else if (menu_sel == 3) {
                    shutdown_zelda_ui();
                    return 0;
                }
                continue;
            }

            if (key == 'e' || key == 'E') {
                show_inventory_menu(&g_hero);
                continue;
            }

            process_hero_movement(&g_hero, key);
        }
    }

    shutdown_zelda_ui();
    return 0;
}
