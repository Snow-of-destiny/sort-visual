# 排序算法可视化演示系统
# 默认使用 MinGW-w64 的 gcc；也可 make CC=tcc

CC      ?= gcc
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra -DUNICODE -D_UNICODE
LDFLAGS ?= -mwindows
LDLIBS  ?= -luser32 -lgdi32

APP_SRC  = main.c datasets.c player.c \
           core/sort.c core/recorder.c core/metrics.c \
           ui/window.c ui/render.c
TEST_SRC = tests/test_sort.c datasets.c \
           core/sort.c core/recorder.c core/metrics.c
TEST_E_SRC = tests/test_player_datasets.c player.c datasets.c \
             core/sort.c core/recorder.c core/metrics.c
HEADERS  = core/sort.h core/recorder.h core/metrics.h datasets.h player.h \
           ui/app.h ui/render.h ui/window.h ui/style.h

APP_EXE  = sort_visual.exe
TEST_EXE = test_sort.exe
TEST_E_EXE = test_player_datasets.exe

all: $(APP_EXE) $(TEST_EXE) $(TEST_E_EXE)

$(APP_EXE): $(APP_SRC) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ $(APP_SRC) $(LDFLAGS) $(LDLIBS)

$(TEST_EXE): $(TEST_SRC) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ $(TEST_SRC)

$(TEST_E_EXE): $(TEST_E_SRC) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ $(TEST_E_SRC)

test: $(TEST_EXE) $(TEST_E_EXE)
	./$(TEST_EXE)
	./$(TEST_E_EXE)

clean:
	rm -f $(APP_EXE) $(TEST_EXE) $(TEST_E_EXE)

.PHONY: all test clean
