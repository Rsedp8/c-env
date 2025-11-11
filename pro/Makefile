CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -pedantic -O2
LDFLAGS ?=
SRC_DIR := src
OBJ_DIR := build/obj
TARGET := build/ecosim
SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))
INCLUDES := -Iinclude

build: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $@ $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

run: build
	$(TARGET)

test:
	@mkdir -p build/tests
	$(CC) $(CFLAGS) $(INCLUDES) tests/test_all.c src/rng.c src/config.c src/rules.c -o build/tests/test_all
	build/tests/test_all

release: CFLAGS += -O3 -march=native
release: clean build

clean:
	rm -rf build

.PHONY: build run test release clean
