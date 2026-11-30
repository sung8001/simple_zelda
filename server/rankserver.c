#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include "../include/game.h"
#include "../include/net.h"

#define DB_PATH "saves/hall_of_fame.bin"

static RankData records[MAX_RECORDS];
static int record_cnt = 0;

static int cmp_rank(const void *a, const void *b) {
    const RankData *ra = (const RankData *)a;
    const RankData *rb = (const RankData *)b;
    if (rb->score != ra->score) {
        return (rb->score > ra->score) ? 1 : -1;
    }
    if (ra->clear_time != rb->clear_time) {
        return (ra->clear_time > rb->clear_time) ? 1 : -1;
    }
    return 0;
}

static void load_db(void) {
    mkdir("saves", 0755);
    int fd = open(DB_PATH, O_RDONLY);
    if (fd < 0) return;
    ssize_t n = read(fd, records, sizeof(records));
    if (n > 0) {
        record_cnt = (int)(n / sizeof(RankData));
    }
    close(fd);
}

static void save_db(void) {
    mkdir("saves", 0755);
    int fd = open(DB_PATH, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return;
    write(fd, records, sizeof(RankData) * record_cnt);
    close(fd);
}

static void make_packet(RankResponse *res, int my_rank) {
    memset(res, 0, sizeof(RankResponse));
    res->total = record_cnt;
    res->my_rank = my_rank;
    res->count = (record_cnt < MAX_RANK_SHOW) ? record_cnt : MAX_RANK_SHOW;
    for (int i = 0; i < res->count; i++) {
        res->list[i] = records[i];
    }
}

int main(int argc, char *argv[]) {
    int port = 9190;
    if (argc >= 2) port = atoi(argv[1]);

    load_db();

    int sfd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(sfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sfd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        return 1;
    }
    listen(sfd, 5);

    printf("🏆 [Zelda Rank Server] %d 포트 대기 중... (기록: %d건)\n", port, record_cnt);

    while (1) {
        struct sockaddr_in caddr;
        socklen_t clen = sizeof(caddr);
        int cfd = accept(sfd, (struct sockaddr *)&caddr, &clen);
        if (cfd < 0) continue;

        PacketCmd cmd;
        if (recv(cfd, &cmd, sizeof(cmd), MSG_PEEK) > 0) {
            if (cmd == REQ_RANK) {
                recv(cfd, &cmd, sizeof(cmd), 0);
                RankResponse res;
                make_packet(&res, -1);
                send(cfd, &res, sizeof(res), 0);
            } else if (cmd == SAVE_RECORD) {
                RankRequest req;
                recv(cfd, &req, sizeof(req), 0);

                RankData item;
                memset(&item, 0, sizeof(RankData));
                strncpy(item.name, req.name, NAME_MAX_LEN - 1);
                item.score = req.score;
                item.clear_time = req.clear_time;
                item.remain_hp = req.remain_hp;

                if (record_cnt < MAX_RECORDS) {
                    records[record_cnt++] = item;
                } else {
                    records[MAX_RECORDS - 1] = item;
                }

                qsort(records, record_cnt, sizeof(RankData), cmp_rank);
                save_db();

                int my_rank = -1;
                for (int i = 0; i < record_cnt; i++) {
                    if (strcmp(records[i].name, item.name) == 0 &&
                        records[i].score == item.score &&
                        records[i].clear_time == item.clear_time) {
                        my_rank = i + 1;
                        break;
                    }
                }

                printf("🏅 신규 기록: %s | %d점 | %.2f초 (%d위)\n",
                       item.name, item.score, item.clear_time, my_rank);

                RankResponse res;
                make_packet(&res, my_rank);
                send(cfd, &res, sizeof(res), 0);
            }
        }
        close(cfd);
    }
    return 0;
}