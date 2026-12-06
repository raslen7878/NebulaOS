CC = gcc
CFLAGS = -O2 -Wall
SDL_FLAGS = $(shell sdl2-config --cflags 2>/dev/null || echo "")
SDL_LIBS = $(shell sdl2-config --libs 2>/dev/null || echo "-lSDL2")

all: fb_simulator simple_compositor

fb_simulator: fb_simulator.c fb_primitives.c window.c
	$(CC) $(CFLAGS) $(SDL_FLAGS) -o $@ fb_simulator.c fb_primitives.c window.c $(SDL_LIBS) -lm

simple_compositor: simple_compositor.c fb_primitives.c window.c
	$(CC) $(CFLAGS) -o $@ simple_compositor.c fb_primitives.c window.c -lm

clean:
	rm -f fb_simulator simple_compositor

.PHONY: all clean
