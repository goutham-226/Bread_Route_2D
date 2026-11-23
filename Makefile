CC      ?= cc
TARGET  := game
SRC     := game.c
PKGS    := sdl2 SDL2_image SDL2_ttf SDL2_mixer

CFLAGS  += -Wall -Wextra -O2 $(shell pkg-config --cflags $(PKGS))
LDLIBS  += $(shell pkg-config --libs $(PKGS))

.PHONY: all run clean deps

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

run: $(TARGET)
	./$(TARGET)

deps:
	brew install sdl2 sdl2_image sdl2_ttf sdl2_mixer pkg-config

clean:
	rm -f $(TARGET)
