# Cross-compile a standalone PE with the import libraries provided by Wine.
WINE_INCLUDE ?= /usr/include/wine
WINE_LIB ?= /usr/lib/wine/x86_64-windows
WARN = -std=c11 -Wall -Wextra -Werror -O2
PE_FLAGS = --target=x86_64-w64-windows-gnu -fuse-ld=lld -nostdlib \
	-isystem $(WINE_INCLUDE)/msvcrt -isystem $(WINE_INCLUDE)/windows \
	-L$(WINE_LIB) -Wl,--subsystem,windows,--entry,start,--strip-all
ROUTES = 1 2

.PHONY: all test
all: $(foreach route,$(ROUTES),build/$(route)/HarborRelay.exe)

build/%/HarborRelay.exe: game.c game.h window.c paint.c harbor.h version.rc version.h
	mkdir -p $(@D)
	llvm-windres -DROUTE=$* -i version.rc -o $(@D)/version.o
	clang $(WARN) $(PE_FLAGS) -DROUTE=$* game.c window.c paint.c $(@D)/version.o \
		-o $@ -luser32 -lgdi32 -lkernel32 -lucrtbase -lwinecrt0

test: $(foreach route,$(ROUTES),build/$(route)/game_test)
	./build/1/game_test
	./build/2/game_test

build/%/game_test: game_test.c game.c game.h version.h
	mkdir -p $(@D)
	$(CC) $(WARN) -DROUTE=$* game_test.c game.c -o $@
