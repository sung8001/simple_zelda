#include "../include/zelda_game.h"
#include "../include/zelda_ui.h"

extern int show_esc_menu(void);
extern int execute_binary_save(const HeroState *hero, int slot);
extern void print_dialog_text(const char *speaker, const char *text);
extern int g_active_slot;
extern int g_battle_abort_action;

static BossMonster g_divine_beasts[4] = {
    {"🐫 신수 바 나보리스", 80, 80, 14, "🐫"},
    {"🐘 신수 바 루타", 110, 110, 17, "🐘"},
    {"🦎 신수 바 루다니아", 150, 150, 21, "🦎"},
    {"🦅 신수 바 메도", 190, 190, 26, "🦅"}
};

static BossMonster g_bosses[4] = {
    {"⚡ 번개의 커스 가논", 140, 140, 20, "⚡"},
    {"💧 물의 커스 가논", 190, 190, 24, "💧"},
    {"🔥 화염의 커스 가논", 260, 260, 30, "🔥"},
    {"🌪️ 바람의 커스 가논", 340, 340, 38, "🌪️"}
};

#define NUM_WORDS 16

// 4대 신수 (페이즈 1: 지역 테마 - 16개씩)
static const char *g_beast_words[4][NUM_WORDS] = {
    {"desert", "sand", "oasis", "dune", "cactus", "camel", "heat", "canyon",
     "mirage", "arid", "pyramid", "nomad", "sunlight", "plateau", "scorch", "valley"},
    {"river", "lake", "coral", "pearl", "scale", "trident", "stream", "palace",
     "spring", "cascade", "lagoon", "harbor", "crystal", "dolphin", "current", "fountain"},
    {"volcano", "mountain", "rock", "stone", "lava", "crater", "cliff", "summit",
     "granite", "boulder", "basalt", "ridge", "pebble", "quarry", "cavern", "highland"},
    {"sky", "cloud", "feather", "wing", "eagle", "flight", "height", "horizon",
     "soar", "glide", "falcon", "nest", "rainbow", "altitude", "heaven", "updraft"}
};

// 4대 커스 가논 (페이즈 2: 속성 테마 - 16개씩)
static const char *g_blight_words[4][NUM_WORDS] = {
    {"thunder", "lightning", "bolt", "spark", "shock", "volt", "static", "charge",
     "electric", "circuit", "plasma", "ampere", "surge", "flash", "magnet", "wattage"},
    {"water", "wave", "ocean", "flood", "tide", "rain", "splash", "bubble",
     "tsunami", "torrent", "deluge", "droplet", "drizzle", "ripple", "abyss", "whirlpool"},
    {"fire", "flame", "blaze", "inferno", "burn", "ember", "magma", "ash",
     "torch", "bonfire", "wildfire", "furnace", "ignite", "flare", "cinder", "hellfire"},
    {"wind", "storm", "gale", "breeze", "gust", "tornado", "cyclone", "typhoon",
     "tempest", "hurricane", "zephyr", "whirlwind", "squall", "monsoon", "blizzard", "vortex"}
};

// 재앙 가논 (1페이즈: 공격/방어 - 16개씩)
static const char *g_attack_words[NUM_WORDS] = {
    "slash", "strike", "thrust", "smash", "blade", "sword", "critical", "impact",
    "pierce", "cleave", "assault", "combo", "shatter", "crush", "frenzy", "breach"
};
static const char *g_defense_words[NUM_WORDS] = {
    "shield", "guard", "block", "dodge", "barrier", "defend", "evade", "parry",
    "protect", "resist", "reflect", "shelter", "armor", "ward", "endure", "steady"
};

// 마수 가논 (2페이즈: 길고 친숙한 공격/방어 영단어 - 16개씩)
static const char *g_ganon_p2_attack_words[NUM_WORDS] = {
    "judgment", "execution", "destroyer", "rampage",
    "extinction", "devastate", "nightmare", "dominion",
    "cataclysm", "apocalypse", "annihilate", "slaughter",
    "onslaught", "vengeance", "ruination", "overpower"
};
static const char *g_ganon_p2_defense_words[NUM_WORDS] = {
    "fortress", "guardian", "protector", "sanctuary",
    "immortal", "invincible", "resistance", "survival",
    "indomitable", "impenetrable", "unbreakable", "safeguard",
    "persistence", "resilience", "endurance", "steadfast"
};

// 필드 몬스터 전용 단어 (보코블린 / 가디언 - 16개씩)
static const char *g_bokoblin_words[NUM_WORDS] = {
    "goblin", "monster", "club", "ambush", "wild", "hunter", "beast", "fierce",
    "savage", "bandit", "outlaw", "prowl", "howl", "claw", "fang", "camp"
};
static const char *g_guardian_words[NUM_WORDS] = {
    "laser", "beam", "target", "ancient", "machine", "sentry", "cannon", "radar",
    "scanner", "reactor", "turret", "energy", "protocol", "system", "sentinel", "optic"
};

// 직전 단어 연속 중복 방지 선택기
static const char *pick_non_repeating(const char *const pool[], int count, int *last_idx) {
    int idx = rand() % count;
    if (count > 1 && idx == *last_idx) {
        idx = (idx + 1 + (rand() % (count - 1))) % count;
    }
    *last_idx = idx;
    return pool[idx];
}

static const char *get_regional_boss_word(int boss_idx, int phase) {
    static int last_beast[4] = {-1, -1, -1, -1};
    static int last_blight[4] = {-1, -1, -1, -1};
    if (phase == 1) return pick_non_repeating(g_beast_words[boss_idx], NUM_WORDS, &last_beast[boss_idx]);
    return pick_non_repeating(g_blight_words[boss_idx], NUM_WORDS, &last_blight[boss_idx]);
}

static const char *get_random_attack_word(int hard_mode) {
    static int last_p1 = -1, last_p2 = -1;
    if (hard_mode) return pick_non_repeating(g_ganon_p2_attack_words, NUM_WORDS, &last_p2);
    return pick_non_repeating(g_attack_words, NUM_WORDS, &last_p1);
}

static const char *get_random_defense_word(int hard_mode) {
    static int last_p1 = -1, last_p2 = -1;
    if (hard_mode) return pick_non_repeating(g_ganon_p2_defense_words, NUM_WORDS, &last_p2);
    return pick_non_repeating(g_defense_words, NUM_WORDS, &last_p1);
}

static const char *get_bokoblin_word(void) {
    static int last_idx = -1;
    return pick_non_repeating(g_bokoblin_words, NUM_WORDS, &last_idx);
}

static const char *get_guardian_word(void) {
    static int last_idx = -1;
    return pick_non_repeating(g_guardian_words, NUM_WORDS, &last_idx);
}

static int execute_qte_typing(const char *phase_label, const char *target_word, double timeout_sec) {
    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);
    WINDOW *win_qte = newwin(6, 52, (max_y - 6) / 2, (max_x - 52) / 2);
    nodelay(win_qte, TRUE);
    keypad(win_qte, TRUE);

    char input_buf[32] = {0};
    int input_len = 0;
    
    struct timeval start_tv, current_tv;
    gettimeofday(&start_tv, NULL);

    int qte_success = 0;

    while (1) {
        gettimeofday(&current_tv, NULL);
        double elapsed = (current_tv.tv_sec - start_tv.tv_sec) + (current_tv.tv_usec - start_tv.tv_usec) / 1000000.0;
        double remain = timeout_sec - elapsed;

        if (remain <= 0.0) {
            qte_success = 0;
            break;
        }

        wclear(win_qte);
        box(win_qte, 0, 0);
        mvwprintw(win_qte, 1, 2, "%s : [ %s ]", phase_label, target_word);
        mvwprintw(win_qte, 2, 2, "남은 시간: %.2f초", remain);
        mvwprintw(win_qte, 4, 2, "> %s_", input_buf);
        wrefresh(win_qte);

        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(STDIN_FILENO, &fds);
        struct timeval tv = {0, 50000};

        int sel = select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv);
        if (sel > 0 && FD_ISSET(STDIN_FILENO, &fds)) {
            int ch = wgetch(win_qte);
            if (ch == '\n' || ch == '\r') {
                if (strcmp(input_buf, target_word) == 0) {
                    qte_success = 1;
                    break;
                } else {
                    qte_success = 0;
                    break;
                }
            } else if ((ch == KEY_BACKSPACE || ch == 127 || ch == '\b') && input_len > 0) {
                input_buf[--input_len] = '\0';
            } else if (ch >= 32 && ch <= 126 && input_len < 30) {
                input_buf[input_len++] = (char)ch;
                input_buf[input_len] = '\0';
            }
        }
    }

    delwin(win_qte);
    return qte_success;
}

static void handle_permadeath(HeroState *hero) {
    (void)hero;
    clear(); box(stdscr, 0, 0);
    mvprintw(get_centered_y(2), get_centered_x("사망했습니다. 게임 오버."), "사망했습니다. 게임 오버.");
    mvprintw(get_centered_y(2) + 2, get_centered_x("(아무 키나 누르면 로비로)"), "(아무 키나 누르면 로비로)");
    refresh(); getch();

    { char p[64]; int s = (g_active_slot >= 1 && g_active_slot <= 3) ? g_active_slot : 1; snprintf(p, sizeof(p), "saves/zelda_slot%d.bin", s); unlink(p); }
}

static void render_battle_center(const BossMonster *boss, const HeroState *hero, int is_player_turn, int highlight, const char *actions[]) {
    clear();
    box(stdscr, 0, 0);

    char boss_line[128];
    char hero_line[128];
    snprintf(boss_line, sizeof(boss_line), "[ %s ]  HP: %d / %d", boss->name, boss->hp, boss->max_hp);
    snprintf(hero_line, sizeof(hero_line), "[ %s ]  HP: %d / %d  |  포션: %d  |  콤보: %d",
             hero->hero_name, hero->current_hp, hero->max_hp, hero->potion_inventory, hero->combo_count);

    const char *divider = "──────────────────────────────────────────────────";
    int start_y = get_centered_y(9);
    if (start_y < 2) start_y = 2;

    attron(A_BOLD | COLOR_PAIR(4));
    mvprintw(start_y, get_centered_x(boss_line), "%s", boss_line);
    attroff(A_BOLD | COLOR_PAIR(4));

    mvprintw(start_y + 1, get_centered_x(divider), "%s", divider);

    mvprintw(start_y + 2, get_centered_x(hero_line), "%s", hero_line);

    if (is_player_turn) {
        for (int i = 0; i < 2; i++) {
            if (i == highlight) {
                char opt_buf[64];
                snprintf(opt_buf, sizeof(opt_buf), "▶ %s", actions[i]);
                attron(A_BOLD | COLOR_PAIR(6));
                mvprintw(start_y + 4 + i, get_centered_x(opt_buf), "%s", opt_buf);
                attroff(A_BOLD | COLOR_PAIR(6));
            } else {
                attron(COLOR_PAIR(6));
                mvprintw(start_y + 4 + i, get_centered_x(actions[i]), "%s", actions[i]);
                attroff(COLOR_PAIR(6));
            }
        }
    } else {
        const char *turn_label = "▶ 적 턴";
        attron(A_BOLD | COLOR_PAIR(2));
        mvprintw(start_y + 5, get_centered_x(turn_label), "%s", turn_label);
        attroff(A_BOLD | COLOR_PAIR(2));
    }

    refresh();
}

void trigger_boss_encounter(HeroState *hero, int boss_idx) {
    if (hero->boss_slain[boss_idx]) return;

    int phase = 1;
    BossMonster boss = g_divine_beasts[boss_idx];
    int highlight = 0;
    int mipha_used_in_battle = 0;
    int is_player_turn = 1;
    int battle_max_combo = 0;
    const char *actions[] = {"공격", "포션"};

    if (boss_idx == 0) {
        print_dialog_text("우르보사", "고대 신수...");
        print_dialog_text("우르보사", "바 나보리스");
        print_dialog_text("우르보사", "침식했다");
        print_dialog_text("우르보사", "가논이");
        print_dialog_text("우르보사", "가자");
    } else if (boss_idx == 1) {
        print_dialog_text("미파", "오셨군요");
        print_dialog_text("미파", "100년만에...");
        print_dialog_text("미파", "할수있어요");
        print_dialog_text("미파", "도와주세요");
    } else if (boss_idx == 2) {
        print_dialog_text("다르케르", "친구");
        print_dialog_text("다르케르", "와줬군");
        print_dialog_text("다르케르", "드디어...");
        print_dialog_text("다르케르", "빨리..!");
    } else if (boss_idx == 3) {
        print_dialog_text("리발", "ㄱㄱ");
    }

    while (hero->current_hp > 0) {
        if (boss.hp <= 0 && phase == 1) {
            phase = 2;
            boss = g_bosses[boss_idx];
            is_player_turn = 1;
            if (boss_idx == 0) print_dialog_text("!", "번개의 커스 가논이 나타났습니다.");
            else if (boss_idx == 1) print_dialog_text("!", "물의 커스 가논이 나타났습니다.");
            else if (boss_idx == 2) print_dialog_text("!", "화염의 커스 가논이 나타났습니다.");
            else if (boss_idx == 3) print_dialog_text("!", "바람의 커스 가논이 나타났습니다.");
            continue;
        }
        if (boss.hp <= 0 && phase == 2) {
            break;
        }
        render_battle_center(&boss, hero, is_player_turn, highlight, actions);

        if (is_player_turn) {
            int ch = getch();
            if (ch == 27) {
                int menu_sel = show_esc_menu();
                if (menu_sel == 1) {
                    execute_binary_save(hero, g_active_slot);
                    char save_msg[64];
                    snprintf(save_msg, sizeof(save_msg), "슬롯 %d에 현재 진행 상황을 저장했습니다.", g_active_slot);
                    print_dialog_text("시스템", save_msg);
                } else if (menu_sel == 2 || menu_sel == 3) {
                    g_battle_abort_action = menu_sel;
                    if (hero->pos_y < 10) hero->pos_y += 1;
                    return;
                }
                continue;
            }
            if (ch == KEY_UP || ch == 'w' || ch == 'W') highlight = (highlight - 1 + 2) % 2;
            else if (ch == KEY_DOWN || ch == 's' || ch == 'S') highlight = (highlight + 1) % 2;
            else if (ch == '\n' || ch == ' ') {
                if (highlight == 0) {
                    const char *cmd = get_regional_boss_word(boss_idx, phase);
                    int q_res = execute_qte_typing("공격", cmd, 3.0);
                    if (q_res) {
                        hero->combo_count++;
                        if (hero->combo_count > battle_max_combo) battle_max_combo = hero->combo_count;
                        if (hero->combo_count > hero->max_combo) hero->max_combo = hero->combo_count;
                        int dmg = hero->attack_power + (hero->combo_count * 5) + (rand() % 10);
                        boss.hp -= dmg;
                        print_dialog_text("!", "성공! 적중");
                    } else {
                        hero->combo_count = 0;
                        print_dialog_text("!", "실패! 빗나감");
                    }
                    is_player_turn = 0;
                } else if (highlight == 1) {
                    if (hero->potion_inventory > 0) {
                        hero->current_hp = (hero->current_hp + 60 > hero->max_hp) ? hero->max_hp : hero->current_hp + 60;
                        hero->potion_inventory--;
                        print_dialog_text("!", "HP +60 회복");
                        is_player_turn = 0;
                    } else {
                        print_dialog_text("!", "포션 없음");
                    }
                }
            }
        } else {
            const char *def_cmd = get_regional_boss_word(boss_idx, phase);
            int q_res = execute_qte_typing("방어", def_cmd, 3.0);
            if (q_res) {
                hero->combo_count++;
                if (hero->combo_count > battle_max_combo) battle_max_combo = hero->combo_count;
                if (hero->combo_count > hero->max_combo) hero->max_combo = hero->combo_count;
                hero->current_hp -= (boss.base_damage / 3);
                print_dialog_text("!", "성공! 피해 경감");
            } else {
                hero->combo_count = 0;
                int boss_dmg = boss.base_damage + (rand() % 8);
                hero->current_hp -= boss_dmg;
                print_dialog_text("!", "실패! 피격");
            }

            if (hero->current_hp <= 0 && hero->token_mipha && !mipha_used_in_battle) {
                mipha_used_in_battle = 1;
                hero->current_hp = hero->max_hp;
                print_dialog_text("미파의 증표", "부활! HP 전체 회복");
            }

            is_player_turn = 1;
        }
    }

    if (hero->current_hp <= 0) {
        handle_permadeath(hero);
    } else {
        hero->boss_slain[boss_idx] = 1;
        hero->potion_inventory += 1;
        int combo_bonus = battle_max_combo * 200;
        hero->total_score += 2000 + combo_bonus;

        char reward_msg[128];
        if (boss_idx == 0) {
            print_dialog_text("우르보사", "굿");
            hero->token_urbosa = 1; hero->attack_power += 25;
            snprintf(reward_msg, sizeof(reward_msg), "우르보사의 증표 획득 (공격력 +25) | +%d점", 2000 + combo_bonus);
            print_dialog_text("!", reward_msg);
            print_dialog_text("!", "포션 +1 획득");
        } else if (boss_idx == 1) {
            print_dialog_text("미파", "고마워요");
            hero->token_mipha = 1;
            snprintf(reward_msg, sizeof(reward_msg), "미파의 증표 획득 (사망 시 1회 부활) | +%d점", 2000 + combo_bonus);
            print_dialog_text("!", reward_msg);
            print_dialog_text("!", "포션 +1 획득");
        } else if (boss_idx == 2) {
            print_dialog_text("다르케르", "가논을...");
            hero->token_daruk = 1; hero->max_hp += 50; hero->current_hp += 50;
            snprintf(reward_msg, sizeof(reward_msg), "다르케르의 증표 획득 (최대 체력 +50) | +%d점", 2000 + combo_bonus);
            print_dialog_text("!", reward_msg);
            print_dialog_text("!", "포션 +1 획득");
        } else if (boss_idx == 3) {
            print_dialog_text("리발", "가라");
            hero->token_revali = 1;
            snprintf(reward_msg, sizeof(reward_msg), "리발의 증표 획득 (방향키 연타 시 대시) | +%d점", 2000 + combo_bonus);
            print_dialog_text("!", reward_msg);
            print_dialog_text("!", "포션 +1 획득");
        }
    }
}

void attempt_master_sword_trial(HeroState *hero) {
    if (hero->has_master_sword) return;

    int slain_count = 0;
    for (int i = 0; i < 4; i++) if (hero->boss_slain[i]) slain_count++;

    print_dialog_text("데크나무", "용사...");
    print_dialog_text("데크나무", "이 검은...");
    print_dialog_text("데크나무", "마스터소드");
    print_dialog_text("데크나무", "검의 시험...");
    print_dialog_text("데크나무", "빈다");
    print_dialog_text("데크나무", "행운.");

    int try_pull = prompt_yes_no_dialog(
        "!",
        "마스터소드를 발견하였다"
    );

    if (!try_pull) {
        hero->pos_x = 8; hero->pos_y = 5;
        return;
    }

    if (slain_count >= 2 && hero->max_hp >= 150) {
        hero->has_master_sword = 1;
        hero->attack_power += 40;
        hero->total_score += 1500;
        print_dialog_text("마스터소드", "획득! (공격력 +40, +1500점)");
    } else {
        hero->current_hp -= 30;
        hero->pos_x = 8; hero->pos_y = 5;
        print_dialog_text("마스터소드", "조건 미달! (HP -30)");
        if (hero->current_hp <= 0) handle_permadeath(hero);
    }
}

static void get_last_utf8_char(const char *str, char *out, size_t out_sz) {
    size_t len = strlen(str);
    if (len == 0 || out_sz == 0) {
        if (out_sz > 0) out[0] = 0;
        return;
    }
    size_t idx = len - 1;
    while (idx > 0 && ((unsigned char)str[idx] & 0xC0) == 0x80) {
        idx--;
    }
    size_t char_len = len - idx;
    if (char_len >= out_sz) char_len = out_sz - 1;
    memcpy(out, str + idx, char_len);
    out[char_len] = 0;
}

void trigger_final_ganon_battle(HeroState *hero) {
    int enter_castle = prompt_yes_no_dialog(
        "!",
        "하이랄성에 진입하겠습니까?"
    );

    if (!enter_castle) {
        hero->pos_y = 6;
        return;
    }

    {
        char last_ch[8] = {0};
        char call_last[32] = {0};
        char call_full[64] = {0};
        get_last_utf8_char(hero->hero_name, last_ch, sizeof(last_ch));
        snprintf(call_last, sizeof(call_last), "%s...", last_ch);
        snprintf(call_full, sizeof(call_full), "%s...", hero->hero_name);

        print_dialog_text("젤다", "...");
        print_dialog_text("젤다", call_last);
        print_dialog_text("젤다", call_full);
        print_dialog_text("젤다", "부디...");
        print_dialog_text("젤다", "하이랄에");
        print_dialog_text("젤다", "평원을");
        print_dialog_text("재앙 가논", "크아악!");
    }

    int phase = 1;
    BossMonster ganon = {"👾 재앙 가논", 260, 260, 32, "👾"};

    int highlight = 0;
    int mipha_used_in_battle = 0;
    int is_player_turn = 1;
    int battle_max_combo = 0;
    const char *actions[] = {"공격", "포션"};

    while (hero->current_hp > 0) {
        if (ganon.hp <= 0 && phase == 1) {
            phase = 2;
            ganon = (BossMonster){"👹 마수 가논", 360, 360, 45, "🔥"};
            is_player_turn = 1;
            print_dialog_text("재앙 가논", "쿠륵...");
            print_dialog_text("재앙 가논", "쿠르륵....");
            print_dialog_text("재앙 가논", "쿠륵");
            print_dialog_text("재앙 가논", "...");
            print_dialog_text("재앙 가논", "쿠아아아악!!!");
            continue;
        }

        if (ganon.hp <= 0 && phase == 2) {
            break;
        }

        render_battle_center(&ganon, hero, is_player_turn, highlight, actions);

        if (is_player_turn) {
            int ch = getch();
            if (ch == 27) {
                int menu_sel = show_esc_menu();
                if (menu_sel == 1) {
                    execute_binary_save(hero, g_active_slot);
                    char save_msg[64];
                    snprintf(save_msg, sizeof(save_msg), "슬롯 %d에 현재 진행 상황을 저장했습니다.", g_active_slot);
                    print_dialog_text("시스템", save_msg);
                } else if (menu_sel == 2 || menu_sel == 3) {
                    g_battle_abort_action = menu_sel;
                    if (hero->pos_y < 10) hero->pos_y += 1;
                    return;
                }
                continue;
            }
            if (ch == KEY_UP || ch == 'w' || ch == 'W') highlight = (highlight - 1 + 2) % 2;
            else if (ch == KEY_DOWN || ch == 's' || ch == 'S') highlight = (highlight + 1) % 2;
            else if (ch == '\n' || ch == ' ') {
                if (highlight == 0) {
                    int hard = (phase == 2) ? 1 : 0;
                    double limit = (phase == 2) ? 3.5 : 3.0;
                    const char *cmd = get_random_attack_word(hard);
                    int q_res = execute_qte_typing("공격", cmd, limit);
                    if (q_res) {
                        hero->combo_count++;
                        if (hero->combo_count > battle_max_combo) battle_max_combo = hero->combo_count;
                        if (hero->combo_count > hero->max_combo) hero->max_combo = hero->combo_count;
                        int dmg = (int)(hero->attack_power * 1.8) + (hero->combo_count * 10);
                        ganon.hp -= dmg;
                        print_dialog_text("!", "성공! 적중");
                    } else {
                        hero->combo_count = 0;
                        print_dialog_text("!", "실패! 빗나감");
                    }
                    is_player_turn = 0;
                } else if (highlight == 1) {
                    if (hero->potion_inventory > 0) {
                        hero->current_hp = (hero->current_hp + 60 > hero->max_hp) ? hero->max_hp : hero->current_hp + 60;
                        hero->potion_inventory--;
                        print_dialog_text("!", "HP +60 회복");
                        is_player_turn = 0;
                    } else {
                        print_dialog_text("!", "포션 없음");
                    }
                }
            }
        } else {
            int hard = (phase == 2) ? 1 : 0;
            double limit = (phase == 2) ? 3.5 : 3.0;
            const char *def_cmd = get_random_defense_word(hard);
            int q_res = execute_qte_typing("방어", def_cmd, limit);
            if (q_res) {
                hero->combo_count++;
                if (hero->combo_count > battle_max_combo) battle_max_combo = hero->combo_count;
                if (hero->combo_count > hero->max_combo) hero->max_combo = hero->combo_count;
                hero->current_hp -= (ganon.base_damage / 4);
                print_dialog_text("!", "성공! 피해 경감");
            } else {
                hero->combo_count = 0;
                hero->current_hp -= ganon.base_damage;
                print_dialog_text("!", "실패! 피격");
            }

            if (hero->current_hp <= 0 && hero->token_mipha && !mipha_used_in_battle) {
                mipha_used_in_battle = 1;
                hero->current_hp = hero->max_hp;
                print_dialog_text("미파의 증표", "부활! HP 전체 회복");
            }

            is_player_turn = 1;
        }
    }

    if (hero->current_hp <= 0) {
        handle_permadeath(hero);
    } else {
        hero->ganon_defeated = 1;
        int combo_bonus = battle_max_combo * 300;
        int total_clear_pts = 5000 + combo_bonus;
        hero->total_score += total_clear_pts;

        print_dialog_text("젤다", "...!");
        print_dialog_text("젤다", "해냈다...!");
        print_dialog_text(hero->hero_name, "이겼다!!");

        char clear_msg[128];
        snprintf(clear_msg, sizeof(clear_msg), "재앙 가논 처치 완료! (+5000점 + 콤보 보너스 %d점)", combo_bonus);
        print_dialog_text("클리어", clear_msg);
    }
}

// 필드 보코블린 단판 QTE 조우
void trigger_bokoblin_encounter(HeroState *hero) {
    print_dialog_text("!", "보코블린이 나타났습니다");
    print_dialog_text("보코블린", (rand() % 2 == 0) ? "캬아악" : "크르륵");

    const char *cmd = get_bokoblin_word();
    int q_res = execute_qte_typing("공격", cmd, 3.0);

    if (q_res) {
        hero->total_score += 300;
        print_dialog_text("!", "성공! 적중 (+300점)");
    } else {
        hero->current_hp -= 15;
        print_dialog_text("!", "졌다! (HP-15)");
        if (hero->current_hp <= 0) {
            handle_permadeath(hero);
        }
    }
}

// 하이랄 성 가디언 조우: [가디언 선제공격(방어 QTE) -> 플레이어 반격(공격 QTE)] 총 2회 QTE
void trigger_guardian_encounter(HeroState *hero) {
    print_dialog_text("!", "가디언이 나타났습니다");
    print_dialog_text("가디언", "위잉... 철컥");

    const char *def_cmd = get_guardian_word();
    int def_ok = execute_qte_typing("방어", def_cmd, 3.0);
    if (def_ok) {
        hero->combo_count++;
        if (hero->combo_count > hero->max_combo) hero->max_combo = hero->combo_count;
        hero->current_hp -= 10;
        print_dialog_text("!", "성공! 피해 경감 (HP -10)");
    } else {
        hero->combo_count = 0;
        hero->current_hp -= 25;
        print_dialog_text("!", "실패! 피격 (HP -25)");
    }

    if (hero->current_hp <= 0) {
        handle_permadeath(hero);
        return;
    }

    const char *atk_cmd = get_guardian_word();
    int atk_ok = execute_qte_typing("공격", atk_cmd, 3.0);
    if (atk_ok) {
        hero->combo_count++;
        if (hero->combo_count > hero->max_combo) hero->max_combo = hero->combo_count;
        int gain = 500 + hero->combo_count * 50;
        hero->total_score += gain;
        char msg[96];
        snprintf(msg, sizeof(msg), "성공! 적중 (+%d점)", gain);
        print_dialog_text("!", msg);
    } else {
        hero->combo_count = 0;
        print_dialog_text("!", "실패! 빗나감");
    }
}
