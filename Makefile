CC ?= cc
PKG_CONFIG ?= pkg-config
OUTPUT ?= flyingsymbols
PACKAGES = sdl2 SDL2_ttf fontconfig gtk+-3.0 gdk-pixbuf-2.0 librsvg-2.0
CPPFLAGS += $(shell $(PKG_CONFIG) --cflags $(PACKAGES))
CFLAGS ?= -O2
CFLAGS += -std=c17 -Wall -Wextra
LDLIBS += $(shell $(PKG_CONFIG) --libs $(PACKAGES))

.PHONY: all
all: $(OUTPUT)

$(OUTPUT): flying-symbols.c settings.c settings.h icon-styles.h pride-flags.h
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ flying-symbols.c settings.c $(LDLIBS)