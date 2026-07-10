ifeq ($(CC),cc)
    CC = clang
endif

LIBDIR := lib
SRCDIR := src
BINDIR := bin

CFLAGS ?= -Wall -Wextra -pedantic -std=c23
LDFLAGS ?= -L./$(LIBDIR)
LDLIBS ?=
DEBUG_FLAGS = -DDEBUG -Og -fno-omit-frame-pointer -fno-optimize-sibling-calls -fsanitize=address -g
RELEASE_FLAGS = -DNDEBUG -O3
config ?= debug

ifeq ($(config), debug)
	CFLAGS += $(DEBUG_FLAGS)
else
	CFLAGS += $(RELEASE_FLAGS)
endif

EXTDIR = external
PCG_DIR = $(EXTDIR)/pcgrandom
RAYLIB_DIR = $(EXTDIR)/raylib
CFLAGS += -I$(PCG_DIR)/include -I$(RAYLIB_DIR)/include
LDFLAGS += -L$(PCG_DIR)/lib -L$(RAYLIB_DIR)/lib
LIBS += -lraylib -lpcg_random -lm -lpthread -ldl -lrt -lX11

BINS = $(BINDIR)/game_of_life $(BINDIR)/raylib_test

all: $(BINDIR) $(BINS)

$(BINDIR):
	mkdir -p $(BINDIR)

$(BINDIR)/game_of_life: $(SRCDIR)/game_of_life.c
	$(CC) $< -o $@ $(CFLAGS) $(LDFLAGS) $(LDLIBS) $(LIBS)

$(BINDIR)/raylib_test: $(SRCDIR)/raylib_test.c
	$(CC) $< -o $@ $(CFLAGS) $(LDFLAGS) $(LDLIBS) $(LIBS)

.PHONY: all clean debug release

clean:
	rm -rf $(BINDIR)

debug:
	@$(MAKE) config=debug

release:
	@$(MAKE) config=release