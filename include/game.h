#ifndef GAME_H
#define GAME_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <arpa/inet.h>
#include <sys/time.h>
#include <time.h>
#include <ncursesw/ncurses.h>

#define BOARD_SIZE 11
#define NAME_MAX_LEN 24

typedef struct {
    char name[NAME_MAX_LEN];
    int x, y;
    int hp, max_hp;
    int atk;
    int potions;
    int move_range;
    int has_master_sword;
    int boss_clear[4];

    int token_urbosa;
    int token_mipha;
    int token_daruk;
    int token_revali;

    int combo;
    int max_combo;
    int score;
    int ganon_clear;
    int turns;
    double clear_time;
} Player;

typedef struct {
    char name[48];
    int hp, max_hp;
    int dmg;
    char icon[8];
} Boss;

#endif