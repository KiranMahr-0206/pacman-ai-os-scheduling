CC = gcc
CFLAGS = -Wall -Wextra -g -O2 -D_GNU_SOURCE -pthread -Ibackend -Iai
LDFLAGS = -pthread -lm

BUILD_DIR = build
BACKEND_BIN = $(BUILD_DIR)/pacman_backend

CORE_SRCS = \
	backend/game_state.c \
	backend/backend_server.c \
	backend/scheduler/scheduler.c \
	backend/scheduler/fcfs.c \
	backend/scheduler/round_robin.c \
	backend/scheduler/priority.c \
	backend/scheduler/heuristic.c \
	backend/scheduler/oracle.c \
	backend/scheduler/ai_scheduler.c \
	backend/ghosts/ghost.c \
	backend/ghosts/ghost_worker.c \
	backend/ghosts/pathfinding.c \
	backend/threads/thread_manager.c \
	backend/threads/synchronization.c \
	backend/ipc/pipe_communication.c \
	backend/powerups/powerups.c \
	backend/powerups/extra_ghost.c \
	backend/evaluation/metrics.c \
	backend/evaluation/recorder.c \
	backend/evaluation/replay.c

CORE_OBJS = $(patsubst %.c,$(BUILD_DIR)/%.o,$(CORE_SRCS))
MAIN_OBJ = $(BUILD_DIR)/backend/main.o

TEST_BINS = \
	$(BUILD_DIR)/test_scheduler \
	$(BUILD_DIR)/test_threads \
	$(BUILD_DIR)/test_ipc \
	$(BUILD_DIR)/test_ai

.PHONY: all clean test tsan

all: $(BACKEND_BIN)

$(BACKEND_BIN): $(CORE_OBJS) $(MAIN_OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD_DIR)/test_scheduler: tests/test_scheduler.c $(CORE_OBJS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(BUILD_DIR)/test_threads: tests/test_threads.c $(CORE_OBJS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(BUILD_DIR)/test_ipc: tests/test_ipc.c $(CORE_OBJS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(BUILD_DIR)/test_ai: tests/test_ai.c $(CORE_OBJS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

test: all $(TEST_BINS)
	./$(BUILD_DIR)/test_scheduler
	./$(BUILD_DIR)/test_threads
	./$(BUILD_DIR)/test_ipc
	./$(BUILD_DIR)/test_ai
	python3 tests/test_workloads.py

tsan:
	$(CC) -Wall -Wextra -g -O1 -fsanitize=thread -pthread -Ibackend -Iai backend/main.c $(CORE_SRCS) -o $(BUILD_DIR)/pacman_backend_tsan -pthread -lm

clean:
	rm -rf $(BUILD_DIR)
