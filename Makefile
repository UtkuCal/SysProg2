# SysProg2 - Mini-shell ve dosya sistemi analiz araci
CC      := gcc
CFLAGS  := -std=c11 -Wall -Wextra -Wpedantic -g -D_POSIX_C_SOURCE=200809L -Iinclude
TARGET  := minishell

SRC     := $(wildcard src/*.c)
OBJ     := $(SRC:src/%.c=build/%.o)

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) -c $< -o $@

build:
	mkdir -p build

test: $(TARGET)
	bash tests/test_suite.sh

clean:
	rm -rf build $(TARGET) tests/tmp_* bench_out
