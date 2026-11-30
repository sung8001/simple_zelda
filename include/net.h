#ifndef NET_H
#define NET_H

#include "game.h"

#define MAX_RANK_SHOW 10
#define MAX_RECORDS 100

typedef enum {
    REQ_RANK = 1,
    SAVE_RECORD = 2
} PacketCmd;

typedef struct {
    char name[NAME_MAX_LEN];
    int score;
    double clear_time;
    int remain_hp;
} RankData;

typedef struct {
    int count;
    int total;
    int my_rank;
    RankData list[MAX_RANK_SHOW];
} RankResponse;

typedef struct {
    PacketCmd cmd;
    char name[NAME_MAX_LEN];
    int score;
    double clear_time;
    int remain_hp;
} RankRequest;

#endif