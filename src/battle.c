#include "../include/game.h"
#include "../include/ui.h"

extern int show_pause_menu(void);
extern int save_game(const Player *p, int slot);
extern void print_dialog(const char *speaker, const char *text);
extern int cur_slot;
extern int battle_exit_code;

static Boss beasts[4] = {
    {"🐫 신수 바 나보리스", 80, 80, 14, "🐫"},
    {"🐘 신수 바 루타", 110, 110, 17, "🐘"},
    {"🦎 신수 바 루다니아", 150, 150, 21, "🦎"},
    {"🦅 신수 바 메도", 190, 190, 26, "🦅"}
};

static Boss blights[4] = {
    {"⚡ 번개의 커스 가논", 140, 140, 20, "⚡"},
    {"💧 물의 커스 가논", 190, 190, 24, "💧"},
    {"🔥 화염의 커스 가논", 260, 260, 30, "🔥"},
    {"🌪️ 바람의 커스 가논", 340, 340, 38, "🌪️"}
};

#define WORD_CNT 16

static const char *beast_words[4][WORD_CNT] = {
    {"desert", "sand", "oasis", "dune", "cactus", "camel", "heat", "canyon",
     "mirage", "arid", "pyramid", "nomad", "sunlight", "plateau", "scorch", "valley"},
    {"river", "lake", "coral", "pearl", "scale", "trident", "stream", "palace",
     "spring", "cascade", "lagoon", "harbor", "crystal", "dolphin", "current", "fountain"},
    {"volcano", "mountain", "rock", "stone", "lava", "crater", "cliff", "summit",
     "granite", "boulder", "basalt", "ridge", "pebble", "quarry", "cavern", "highland"},
    {"sky", "cloud", "feather", "wing", "eagle", "flight", "height", "horizon",
     "soar", "glide", "falcon", "nest", "rainbow", "altitude", "heaven", "updraft"}
};

static const char *blight_words[4][WORD_CNT] = {
    {"thunder", "lightning", "bolt", "spark", "shock", "volt", "static", "charge",
     "electric", "circuit", "plasma", "ampere", "surge", "flash", "magnet", "wattage"},
    {"water", "wave", "ocean", "flood", "tide", "rain", "splash", "bubble",
     "tsunami", "torrent", "deluge", "droplet", "drizzle", "ripple", "abyss", "whirlpool"},
    {"fire", "flame", "blaze", "inferno", "burn", "ember", "magma", "ash",
     "torch", "bonfire", "wildfire", "furnace", "ignite", "flare", "cinder", "hellfire"},
    {"wind", "storm", "gale", "breeze", "gust", "tornado", "cyclone", "typhoon",
     "tempest", "hurricane", "zephyr", "whirlwind", "squall", "monsoon", "blizzard", "vortex"}
};

static const char *atk_words[WORD_CNT] = {
    "slash", "strike", "thrust", "smash", "blade", "sword", "critical", "impact",
    "pierce", "cleave", "assault", "combo", "shatter", "crush", "frenzy", "breach"
};

static const char *def_words[WORD_CNT] = {
    "shield", "guard", "block", "dodge", "barrier", "defend", "evade", "parry",
    "protect", "resist", "reflect", "shelter", "armor", "ward", "endure", "steady"
};

static const char *ganon_p2_atk[WORD_CNT] = {
    "judgment", "execution", "destroyer", "rampage",
    "extinction", "devastate", "nightmare", "dominion",
    "cataclysm", "apocalypse", "annihilate", "slaughter",
    "onslaught", "vengeance", "ruination", "overpower"
};

static const char *ganon_p2_def[WORD_CNT] = {
    "fortress", "guardian", "protector", "sanctuary",
    "immortal", "invincible", "resistance", "survival",
    "indomitable", "impenetrable", "unbreakable", "safeguard",
    "persistence", "resilience", "endurance", "steadfast"
};

static const char *boko_words[WORD_CNT] = {
    "goblin", "monster", "club", "ambush", "wild", "hunter", "beast", "fierce",
    "savage", "bandit", "outlaw", "prowl", "howl", "claw", "fang", "camp"
};

static const char *guard_words[WORD_CNT] = {
    "laser", "beam", "target", "ancient", "machine", "sentry", "cannon", "radar",
    "scanner", "reactor", "turret", "energy", "protocol", "system", "sentinel", "optic"
};

static const char *pick_word(const char *const pool[], int cnt, int *prev) {
    int idx = rand() % cnt;
    if (cnt > 1 && idx == *prev) {
        idx = (idx + 1 + (rand() % (cnt - 1))) % cnt;
    }
    *prev = idx;
    return pool[idx];
}

static const char *get_boss_word(int boss_idx, int phase) {
    static int prev1[4] = {-1, -1, -1, -1};
    static int prev2[4] = {-1, -1, -1, -1};
    if (phase == 1) return pick_word(beast_words[boss_idx], WORD_CNT, &prev1[boss_idx]);
    return pick_word(blight_words[boss_idx], WORD_CNT, &prev2[boss_idx]);
}

static const char *get_atk_word(int hard) {
    static int p1 = -1, p2 = -1;
    if (hard) return pick_word(ganon_p2_atk, WORD_CNT, &p2);
    return pick_word(atk_words, WORD_CNT, &p1);
}

static const char *get_def_word(int hard) {
    static int p1 = -1, p2 = -1;
    if (hard) return pick_word(ganon_p2_def, WORD_CNT, &p2);
    return pick_word(def_words, WORD_CNT, &p1);
}

static const char *get_boko_word(void) {
    static int prev = -1;
    return pick_word(boko_words, WORD_CNT, &prev);
}

static const char *get_guard_word(void) {
    static int prev = -1;
    return pick_word(guard_words, WORD_CNT, &prev);
}

static int run_qte(const char *label, const char *target, double limit_sec) {
    int my, mx;
    getmaxyx(stdscr, my, mx);
    WINDOW *w = newwin(6, 52, (my - 6) / 2, (mx - 52) / 2);
    nodelay(w, TRUE);
    keypad(w, TRUE);

    char buf[32] = {0};
    int len = 0;

    struct timeval st, now;
    gettimeofday(&st, NULL);

    int ok = 0;

    while (1) {
        gettimeofday(&now, NULL);
        double elapsed = (now.tv_sec - st.tv_sec) + (now.tv_usec - st.tv_usec) / 1000000.0;
        double left = limit_sec - elapsed;

        if (left <= 0.0) {
            ok = 0;
            break;
        }

        wclear(w);
        box(w, 0, 0);
        mvwprintw(w, 1, 2, "%s : [ %s ]", label, target);
        mvwprintw(w, 2, 2, "남은 시간: %.2f초", left);
        mvwprintw(w, 4, 2, "> %s_", buf);
        wrefresh(w);

        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(STDIN_FILENO, &fds);
        struct timeval tv = {0, 50000};

        int sel = select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv);
        if (sel > 0 && FD_ISSET(STDIN_FILENO, &fds)) {
            int ch = wgetch(w);
            if (ch == '\n' || ch == '\r') {
                ok = (strcmp(buf, target) == 0) ? 1 : 0;
                break;
            } else if ((ch == KEY_BACKSPACE || ch == 127 || ch == '\b') && len > 0) {
                buf[--len] = '\0';
            } else if (ch >= 32 && ch <= 126 && len < 30) {
                buf[len++] = (char)ch;
                buf[len] = '\0';
            }
        }
    }

    delwin(w);
    return ok;
}

static void on_player_dead(void) {
    clear();
    box(stdscr, 0, 0);
    mvprintw(center_y(2), center_x("사망했습니다. 게임 오버."), "사망했습니다. 게임 오버.");
    mvprintw(center_y(2) + 2, center_x("(아무 키나 누르면 로비로)"), "(아무 키나 누르면 로비로)");
    refresh();
    getch();

    char path[64];
    int s = (cur_slot >= 1 && cur_slot <= 3) ? cur_slot : 1;
    snprintf(path, sizeof(path), "saves/zelda_slot%d.bin", s);
    unlink(path);
}

static void draw_battle(const Boss *b, const Player *p, int my_turn, int sel, const char *opts[]) {
    clear();
    box(stdscr, 0, 0);

    char b_line[128];
    char p_line[128];
    snprintf(b_line, sizeof(b_line), "[ %s ]  HP: %d / %d", b->name, b->hp, b->max_hp);
    snprintf(p_line, sizeof(p_line), "[ %s ]  HP: %d / %d  |  포션: %d  |  콤보: %d",
             p->name, p->hp, p->max_hp, p->potions, p->combo);

    const char *line = "──────────────────────────────────────────────────";
    int sy = center_y(9);
    if (sy < 2) sy = 2;

    attron(A_BOLD | COLOR_PAIR(4));
    mvprintw(sy, center_x(b_line), "%s", b_line);
    attroff(A_BOLD | COLOR_PAIR(4));

    mvprintw(sy + 1, center_x(line), "%s", line);
    mvprintw(sy + 2, center_x(p_line), "%s", p_line);

    if (my_turn) {
        for (int i = 0; i < 2; i++) {
            if (i == sel) {
                char tmp[64];
                snprintf(tmp, sizeof(tmp), "▶ %s", opts[i]);
                attron(A_BOLD | COLOR_PAIR(6));
                mvprintw(sy + 4 + i, center_x(tmp), "%s", tmp);
                attroff(A_BOLD | COLOR_PAIR(6));
            } else {
                attron(COLOR_PAIR(6));
                mvprintw(sy + 4 + i, center_x(opts[i]), "%s", opts[i]);
                attroff(COLOR_PAIR(6));
            }
        }
    } else {
        const char *enemy_msg = "▶ 적 턴";
        attron(A_BOLD | COLOR_PAIR(2));
        mvprintw(sy + 5, center_x(enemy_msg), "%s", enemy_msg);
        attroff(A_BOLD | COLOR_PAIR(2));
    }

    refresh();
}

void start_boss_battle(Player *p, int idx) {
    if (p->boss_clear[idx]) return;

    int phase = 1;
    Boss b = beasts[idx];
    int sel = 0;
    int mipha_used = 0;
    int my_turn = 1;
    int local_max_combo = 0;
    const char *opts[] = {"공격", "포션"};

    if (idx == 0) {
        print_dialog("우르보사", "고대 신수...");
        print_dialog("우르보사", "바 나보리스");
        print_dialog("우르보사", "침식했다");
        print_dialog("우르보사", "가논이");
        print_dialog("우르보사", "가자");
    } else if (idx == 1) {
        print_dialog("미파", "오셨군요");
        print_dialog("미파", "100년만에...");
        print_dialog("미파", "할수있어요");
        print_dialog("미파", "도와주세요");
    } else if (idx == 2) {
        print_dialog("다르케르", "친구");
        print_dialog("다르케르", "와줬군");
        print_dialog("다르케르", "드디어...");
        print_dialog("다르케르", "빨리..!");
    } else if (idx == 3) {
        print_dialog("리발", "ㄱㄱ");
    }

    while (p->hp > 0) {
        if (b.hp <= 0 && phase == 1) {
            phase = 2;
            b = blights[idx];
            my_turn = 1;
            if (idx == 0) print_dialog("!", "번개의 커스 가논이 나타났습니다.");
            else if (idx == 1) print_dialog("!", "물의 커스 가논이 나타났습니다.");
            else if (idx == 2) print_dialog("!", "화염의 커스 가논이 나타났습니다.");
            else if (idx == 3) print_dialog("!", "바람의 커스 가논이 나타났습니다.");
            continue;
        }
        if (b.hp <= 0 && phase == 2) break;

        draw_battle(&b, p, my_turn, sel, opts);

        if (my_turn) {
            int ch = getch();
            if (ch == 27) {
                int m = show_pause_menu();
                if (m == 1) {
                    save_game(p, cur_slot);
                    char msg[64];
                    snprintf(msg, sizeof(msg), "슬롯 %d에 현재 진행 상황을 저장했습니다.", cur_slot);
                    print_dialog("시스템", msg);
                } else if (m == 2 || m == 3) {
                    battle_exit_code = m;
                    if (p->y < 10) p->y += 1;
                    return;
                }
                continue;
            }
            if (ch == KEY_UP || ch == 'w' || ch == 'W') sel = (sel - 1 + 2) % 2;
            else if (ch == KEY_DOWN || ch == 's' || ch == 'S') sel = (sel + 1) % 2;
            else if (ch == '\n' || ch == ' ') {
                if (sel == 0) {
                    const char *word = get_boss_word(idx, phase);
                    if (run_qte("공격", word, 3.0)) {
                        p->combo++;
                        if (p->combo > local_max_combo) local_max_combo = p->combo;
                        if (p->combo > p->max_combo) p->max_combo = p->combo;
                        int dmg = p->atk + (p->combo * 5) + (rand() % 10);
                        b.hp -= dmg;
                        print_dialog("!", "성공! 적중");
                    } else {
                        p->combo = 0;
                        print_dialog("!", "실패! 빗나감");
                    }
                    my_turn = 0;
                } else {
                    if (p->potions > 0) {
                        p->hp = (p->hp + 60 > p->max_hp) ? p->max_hp : p->hp + 60;
                        p->potions--;
                        print_dialog("!", "HP +60 회복");
                        my_turn = 0;
                    } else {
                        print_dialog("!", "포션 없음");
                    }
                }
            }
        } else {
            const char *word = get_boss_word(idx, phase);
            if (run_qte("방어", word, 3.0)) {
                p->combo++;
                if (p->combo > local_max_combo) local_max_combo = p->combo;
                if (p->combo > p->max_combo) p->max_combo = p->combo;
                p->hp -= (b.dmg / 3);
                print_dialog("!", "성공! 피해 경감");
            } else {
                p->combo = 0;
                p->hp -= b.dmg + (rand() % 8);
                print_dialog("!", "실패! 피격");
            }

            if (p->hp <= 0 && p->token_mipha && !mipha_used) {
                mipha_used = 1;
                p->hp = p->max_hp;
                print_dialog("미파의 증표", "부활! HP 전체 회복");
            }
            my_turn = 1;
        }
    }

    if (p->hp <= 0) {
        on_player_dead();
    } else {
        p->boss_clear[idx] = 1;
        p->potions += 1;
        int bonus = local_max_combo * 200;
        p->score += 2000 + bonus;

        char msg[128];
        if (idx == 0) {
            print_dialog("우르보사", "굿");
            p->token_urbosa = 1;
            p->atk += 25;
            snprintf(msg, sizeof(msg), "우르보사의 증표 획득 (공격력 +25) | +%d점", 2000 + bonus);
            print_dialog("!", msg);
            print_dialog("!", "포션 +1 획득");
        } else if (idx == 1) {
            print_dialog("미파", "고마워요");
            p->token_mipha = 1;
            snprintf(msg, sizeof(msg), "미파의 증표 획득 (사망 시 1회 부활) | +%d점", 2000 + bonus);
            print_dialog("!", msg);
            print_dialog("!", "포션 +1 획득");
        } else if (idx == 2) {
            print_dialog("다르케르", "가논을...");
            p->token_daruk = 1;
            p->max_hp += 50;
            p->hp += 50;
            snprintf(msg, sizeof(msg), "다르케르의 증표 획득 (최대 체력 +50) | +%d점", 2000 + bonus);
            print_dialog("!", msg);
            print_dialog("!", "포션 +1 획득");
        } else if (idx == 3) {
            print_dialog("리발", "가라");
            p->token_revali = 1;
            snprintf(msg, sizeof(msg), "리발의 증표 획득 (방향키 연타 시 대시) | +%d점", 2000 + bonus);
            print_dialog("!", msg);
            print_dialog("!", "포션 +1 획득");
        }
    }
}

void try_master_sword(Player *p) {
    if (p->has_master_sword) return;

    int cleared = 0;
    for (int i = 0; i < 4; i++) {
        if (p->boss_clear[i]) cleared++;
    }

    print_dialog("데크나무", "용사...");
    print_dialog("데크나무", "이 검은...");
    print_dialog("데크나무", "마스터소드");
    print_dialog("데크나무", "검의 시험...");
    print_dialog("데크나무", "빈다");
    print_dialog("데크나무", "행운.");

    if (!ask_yes_no("!", "마스터소드를 발견하였다")) {
        p->x = 8;
        p->y = 5;
        return;
    }

    if (cleared >= 2 && p->max_hp >= 150) {
        p->has_master_sword = 1;
        p->atk += 40;
        p->score += 1500;
        print_dialog("마스터소드", "획득! (공격력 +40, +1500점)");
    } else {
        p->hp -= 30;
        p->x = 8;
        p->y = 5;
        print_dialog("마스터소드", "조건 미달! (HP -30)");
        if (p->hp <= 0) on_player_dead();
    }
}

static void get_last_char(const char *str, char *out, size_t sz) {
    size_t len = strlen(str);
    if (len == 0 || sz == 0) {
        if (sz > 0) out[0] = 0;
        return;
    }
    size_t idx = len - 1;
    while (idx > 0 && ((unsigned char)str[idx] & 0xC0) == 0x80) idx--;
    size_t clen = len - idx;
    if (clen >= sz) clen = sz - 1;
    memcpy(out, str + idx, clen);
    out[clen] = 0;
}

void start_ganon_battle(Player *p) {
    if (!ask_yes_no("!", "하이랄성에 진입하겠습니까?")) {
        p->y = 6;
        return;
    }

    char last_ch[8] = {0};
    char call1[32] = {0};
    char call2[64] = {0};
    get_last_char(p->name, last_ch, sizeof(last_ch));
    snprintf(call1, sizeof(call1), "%s...", last_ch);
    snprintf(call2, sizeof(call2), "%s...", p->name);

    print_dialog("젤다", "...");
    print_dialog("젤다", call1);
    print_dialog("젤다", call2);
    print_dialog("젤다", "부디...");
    print_dialog("젤다", "하이랄에");
    print_dialog("젤다", "평원을");
    print_dialog("재앙 가논", "크아악!");

    int phase = 1;
    Boss ganon = {"👾 재앙 가논", 260, 260, 32, "👾"};

    int sel = 0;
    int mipha_used = 0;
    int my_turn = 1;
    int local_max_combo = 0;
    const char *opts[] = {"공격", "포션"};

    while (p->hp > 0) {
        if (ganon.hp <= 0 && phase == 1) {
            phase = 2;
            ganon = (Boss){"👹 마수 가논", 360, 360, 45, "🔥"};
            my_turn = 1;
            print_dialog("재앙 가논", "쿠륵...");
            print_dialog("재앙 가논", "쿠르륵....");
            print_dialog("재앙 가논", "쿠륵");
            print_dialog("재앙 가논", "...");
            print_dialog("재앙 가논", "쿠아아아악!!!");
            continue;
        }
        if (ganon.hp <= 0 && phase == 2) break;

        draw_battle(&ganon, p, my_turn, sel, opts);

        if (my_turn) {
            int ch = getch();
            if (ch == 27) {
                int m = show_pause_menu();
                if (m == 1) {
                    save_game(p, cur_slot);
                    char msg[64];
                    snprintf(msg, sizeof(msg), "슬롯 %d에 현재 진행 상황을 저장했습니다.", cur_slot);
                    print_dialog("시스템", msg);
                } else if (m == 2 || m == 3) {
                    battle_exit_code = m;
                    if (p->y < 10) p->y += 1;
                    return;
                }
                continue;
            }
            if (ch == KEY_UP || ch == 'w' || ch == 'W') sel = (sel - 1 + 2) % 2;
            else if (ch == KEY_DOWN || ch == 's' || ch == 'S') sel = (sel + 1) % 2;
            else if (ch == '\n' || ch == ' ') {
                if (sel == 0) {
                    int hard = (phase == 2);
                    double limit = hard ? 3.5 : 3.0;
                    const char *word = get_atk_word(hard);
                    if (run_qte("공격", word, limit)) {
                        p->combo++;
                        if (p->combo > local_max_combo) local_max_combo = p->combo;
                        if (p->combo > p->max_combo) p->max_combo = p->combo;
                        int dmg = (int)(p->atk * 1.8) + (p->combo * 10);
                        ganon.hp -= dmg;
                        print_dialog("!", "성공! 적중");
                    } else {
                        p->combo = 0;
                        print_dialog("!", "실패! 빗나감");
                    }
                    my_turn = 0;
                } else {
                    if (p->potions > 0) {
                        p->hp = (p->hp + 60 > p->max_hp) ? p->max_hp : p->hp + 60;
                        p->potions--;
                        print_dialog("!", "HP +60 회복");
                        my_turn = 0;
                    } else {
                        print_dialog("!", "포션 없음");
                    }
                }
            }
        } else {
            int hard = (phase == 2);
            double limit = hard ? 3.5 : 3.0;
            const char *word = get_def_word(hard);
            if (run_qte("방어", word, limit)) {
                p->combo++;
                if (p->combo > local_max_combo) local_max_combo = p->combo;
                if (p->combo > p->max_combo) p->max_combo = p->combo;
                p->hp -= (ganon.dmg / 4);
                print_dialog("!", "성공! 피해 경감");
            } else {
                p->combo = 0;
                p->hp -= ganon.dmg;
                print_dialog("!", "실패! 피격");
            }

            if (p->hp <= 0 && p->token_mipha && !mipha_used) {
                mipha_used = 1;
                p->hp = p->max_hp;
                print_dialog("미파의 증표", "부활! HP 전체 회복");
            }
            my_turn = 1;
        }
    }

    if (p->hp <= 0) {
        on_player_dead();
    } else {
        p->ganon_clear = 1;
        int bonus = local_max_combo * 300;
        p->score += 5000 + bonus;

        print_dialog("젤다", "...!");
        print_dialog("젤다", "해냈다...!");
        print_dialog(p->name, "이겼다!!");

        char msg[128];
        snprintf(msg, sizeof(msg), "재앙 가논 처치 완료! (+5000점 + 콤보 보너스 %d점)", bonus);
        print_dialog("클리어", msg);
    }
}

void encounter_bokoblin(Player *p) {
    print_dialog("!", "보코블린이 나타났습니다");
    print_dialog("보코블린", (rand() % 2 == 0) ? "캬아악" : "크르륵");

    if (run_qte("공격", get_boko_word(), 3.0)) {
        p->score += 300;
        print_dialog("!", "성공! 적중 (+300점)");
    } else {
        p->hp -= 15;
        print_dialog("!", "졌다! (HP-15)");
        if (p->hp <= 0) on_player_dead();
    }
}

void encounter_guardian(Player *p) {
    print_dialog("!", "가디언이 나타났습니다");
    print_dialog("가디언", "위잉... 철컥");

    if (run_qte("방어", get_guard_word(), 3.0)) {
        p->combo++;
        if (p->combo > p->max_combo) p->max_combo = p->combo;
        p->hp -= 10;
        print_dialog("!", "성공! 피해 경감 (HP -10)");
    } else {
        p->combo = 0;
        p->hp -= 25;
        print_dialog("!", "실패! 피격 (HP -25)");
    }

    if (p->hp <= 0) {
        on_player_dead();
        return;
    }

    if (run_qte("공격", get_guard_word(), 3.0)) {
        p->combo++;
        if (p->combo > p->max_combo) p->max_combo = p->combo;
        int gain = 500 + p->combo * 50;
        p->score += gain;
        char msg[96];
        snprintf(msg, sizeof(msg), "성공! 적중 (+%d점)", gain);
        print_dialog("!", msg);
    } else {
        p->combo = 0;
        print_dialog("!", "실패! 빗나감");
    }
}