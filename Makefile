PKG_CONFIG ?= pkg-config
BUILD_DIR ?= build
PACKAGE_DIR ?= dist
CLANG_FORMAT ?= clang-format-19
MANGA_PACKAGES = sdl2 SDL2_ttf SDL2_image libzip expat jansson libcrypto
MANGA_CFLAGS = $(shell $(PKG_CONFIG) --cflags $(MANGA_PACKAGES))
MANGA_LIBS = $(shell $(PKG_CONFIG) --libs $(MANGA_PACKAGES))
CPPFLAGS += -D_POSIX_C_SOURCE=200809L -D_FILE_OFFSET_BITS=64 -Isrc
WARNINGS = -std=c11 -Wall -Wextra -Werror
MANGA_SOURCES = $(wildcard src/manga/*.c)
TEST_SOURCES = $(wildcard tests/manga/test_*.c)
TEST_BINS = $(patsubst tests/manga/%.c,$(BUILD_DIR)/manga/%,$(TEST_SOURCES))
MANGA_OBJECTS = $(patsubst %.c,$(BUILD_DIR)/obj/%.o,$(MANGA_SOURCES))
APP_OBJECT = $(BUILD_DIR)/obj/src/main.o
TEST_SUPPORT = $(BUILD_DIR)/obj/tests/manga/fixtures.o
TEST_OBJECTS = $(patsubst %.c,$(BUILD_DIR)/obj/%.o,$(TEST_SOURCES))

.PHONY: all test coverage check-package lint format-check
all: $(BUILD_DIR)/manga-reader $(BUILD_DIR)/icon.png

$(BUILD_DIR)/icon.png: assets/manga-reader.png
	install -Dm644 "$<" "$@"

$(BUILD_DIR)/manga-reader: $(APP_OBJECT) $(MANGA_OBJECTS)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o "$@" $(MANGA_LIBS) $(LDLIBS) -lm -pthread

test: $(TEST_BINS)
	@set -e; for test in $(TEST_BINS); do "$$test"; done

.SECONDARY: $(MANGA_OBJECTS) $(TEST_SUPPORT) $(TEST_OBJECTS)
$(BUILD_DIR)/manga/test_%: $(BUILD_DIR)/obj/tests/manga/test_%.o $(TEST_SUPPORT) $(MANGA_OBJECTS)
	mkdir -p "$(@D)"
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o "$@" $(MANGA_LIBS) $(LDLIBS) -lm -pthread

$(BUILD_DIR)/obj/%.o: %.c Makefile
	mkdir -p "$(@D)"
	$(CC) $(CPPFLAGS) $(MANGA_CFLAGS) $(WARNINGS) $(CFLAGS) -MMD -MP -c "$<" -o "$@"

-include $(APP_OBJECT:.o=.d) $(MANGA_OBJECTS:.o=.d) $(TEST_SUPPORT:.o=.d) $(TEST_OBJECTS:.o=.d)

coverage:
	@if [ -d "$(BUILD_DIR)/coverage" ]; then find "$(BUILD_DIR)/coverage" -name '*.gcda' -delete; fi
	$(MAKE) test BUILD_DIR="$(BUILD_DIR)/coverage" CFLAGS="--coverage -O0 -g"
	@if find "$(BUILD_DIR)/coverage/obj" -name '*.gcno' -print -quit | grep -q .; then \
	  gcov -n $(patsubst $(BUILD_DIR)/%.o,$(BUILD_DIR)/coverage/%.gcno,$(MANGA_OBJECTS) $(TEST_SUPPORT) $(TEST_OBJECTS)); \
	else echo "No coverage data available"; exit 1; fi

check-package:
	sh tests/manga/check_package.sh "$(PACKAGE_DIR)"

lint:
	$(CC) $(CPPFLAGS) $(MANGA_CFLAGS) $(WARNINGS) -fsyntax-only src/main.c $(MANGA_SOURCES) $(TEST_SOURCES) tests/manga/fixtures.c
	@for script in scripts/*.sh tests/manga/*.sh .githooks/post-commit; do [ ! -f "$$script" ] || sh -n "$$script" || exit; done

format-check:
	$(CLANG_FORMAT) --dry-run --Werror src/main.c $(wildcard src/manga/*.[ch] tests/manga/*.[ch])
	python3 scripts/check-format.py
