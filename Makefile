CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -D_XOPEN_SOURCE=700
LIBS = -lncursesw

SRC = src/main.c src/ui.c src/battle.c src/map.c src/save.c
HEADERS = include/game.h include/ui.h include/net.h

TARGETS = 2Dzelda rank_server

all: $(TARGETS)

2Dzelda: $(SRC) $(HEADERS)
	@mkdir -p saves
	$(CC) $(CFLAGS) -o 2Dzelda $(SRC) $(LIBS)

rank_server: server/rankserver.c $(HEADERS)
	$(CC) $(CFLAGS) -o rank_server server/rankserver.c

clean:
	rm -f $(TARGETS) zelda_game saves/*.bin