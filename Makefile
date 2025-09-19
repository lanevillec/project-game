#!/usr/bin/make -f
# Simple SDL2 platformer Makefile
# Requires: sdl2, sdl2_image, sdl2_ttf (brew install sdl2 sdl2_image sdl2_ttf)

CC := cc
BIN := finn_platformer

# Find all sources recursively
SRC := $(shell find src -name '*.c')

PKG_CONFIG := $(shell command -v pkg-config 2>/dev/null)
SDL2_CONFIG := $(shell command -v sdl2-config 2>/dev/null)

CFLAGS := -Wall -Wextra -std=c11 -Iinclude \
    -I/opt/homebrew/include -I/usr/local/include
LDFLAGS := -L/opt/homebrew/lib -L/usr/local/lib
LDLIBS := -lSDL2 -lSDL2_image -lSDL2_ttf

# Prefer sdl2-config for SDL2 core if available
ifeq ($(SDL2_CONFIG),)
else
CFLAGS += $(shell sdl2-config --cflags)
LDLIBS += $(shell sdl2-config --libs)
endif

# Use pkg-config for SDL2_image and SDL2_ttf if present
ifeq ($(PKG_CONFIG),)
else
# Allow overriding PKG_CONFIG_PATH from env; default Homebrew path on Apple Silicon
PKG_CONFIG_PATH ?= /opt/homebrew/lib/pkgconfig
export PKG_CONFIG_PATH
CFLAGS += $(shell pkg-config --cflags sdl2 SDL2_image SDL2_ttf 2>/dev/null)
LDLIBS += $(shell pkg-config --libs sdl2 SDL2_image SDL2_ttf 2>/dev/null)
endif

.PHONY: all clean run fmt

all: $(BIN)

$(BIN): $(SRC)
	$(CC) $(CFLAGS) -o $@ $(SRC) $(LDFLAGS) $(LDLIBS)

run: $(BIN)
	./$(BIN)

clean:
	rm -f $(BIN)

fmt:
	clang-format -i $$(find src include -name '*.c' -o -name '*.h') || true
