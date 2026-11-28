PKG_CONFIG ?= pkg-config
BUILD_DIR ?= build

SDL_CFLAGS = $(shell $(PKG_CONFIG) --cflags sdl2 SDL2_ttf)
SDL_LIBS = $(shell $(PKG_CONFIG) --libs sdl2 SDL2_ttf)

DIAGNOSTICS = $(wildcard src/diagnostics/*.c)

.PHONY: all
all: $(BUILD_DIR)/device-diagnostics

$(BUILD_DIR)/device-diagnostics: src/main.c $(DIAGNOSTICS) $(wildcard src/diagnostics/*.h) Makefile
	mkdir -p "$(@D)"
	$(CC) $(CPPFLAGS) $(SDL_CFLAGS) -std=c11 -Wall -Wextra $(CFLAGS) $(LDFLAGS) -o "$@" $(filter %.c,$^) $(SDL_LIBS) $(LDLIBS) -lm -pthread

CPPFLAGS += -D_POSIX_C_SOURCE=200809L -D_FILE_OFFSET_BITS=64 -Isrc
WARNINGS = -std=c11 -Wall -Wextra -Werror
TEST_SOURCES = $(wildcard tests/diagnostics/test_*.c)
TEST_BINS = $(patsubst tests/diagnostics/%.c,$(BUILD_DIR)/%,$(TEST_SOURCES))
PACKAGE_DIR ?= dist
CLANG_FORMAT ?= clang-format-19

.PHONY: test coverage check-package lint format-check
test: $(TEST_BINS)
	@set -e; for test in $(TEST_BINS); do "$$test"; done

TEST_SUPPORT = $(patsubst %.c,$(BUILD_DIR)/obj/%.o,$(DIAGNOSTICS) $(wildcard tests/diagnostics/fixtures.c))
TEST_OBJECTS = $(patsubst %.c,$(BUILD_DIR)/obj/%.o,$(TEST_SOURCES))

.SECONDARY: $(TEST_SUPPORT) $(TEST_OBJECTS)
$(BUILD_DIR)/test_%: $(BUILD_DIR)/obj/tests/diagnostics/test_%.o $(TEST_SUPPORT)
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o "$@" $(SDL_LIBS) -lm -pthread

$(BUILD_DIR)/obj/%.o: %.c Makefile
	mkdir -p "$(@D)"
	$(CC) $(CPPFLAGS) $(SDL_CFLAGS) $(WARNINGS) $(CFLAGS) -MMD -MP -c "$<" -o "$@"

-include $(TEST_SUPPORT:.o=.d) $(TEST_OBJECTS:.o=.d)

coverage:
	@if [ -d "$(BUILD_DIR)/coverage" ]; then find "$(BUILD_DIR)/coverage" -name '*.gcda' -delete; fi
	$(MAKE) test BUILD_DIR="$(BUILD_DIR)/coverage" CFLAGS="--coverage -O0 -g"
	@if find "$(BUILD_DIR)/coverage/obj" -name '*.gcno' -print -quit | grep -q .; then \
	  find "$(BUILD_DIR)/coverage/obj" -name '*.gcno' -exec gcov -n {} +; \
	else echo "No coverage data available"; exit 1; fi

check-package:
	sh tests/diagnostics/check_package.sh "$(PACKAGE_DIR)"

lint:
	$(CC) $(CPPFLAGS) $(SDL_CFLAGS) $(WARNINGS) -fsyntax-only src/main.c $(DIAGNOSTICS) $(TEST_SOURCES) $(wildcard tests/diagnostics/fixtures.c)
	@for script in scripts/*.sh tests/diagnostics/*.sh .githooks/post-commit; do [ ! -f "$$script" ] || sh -n "$$script" || exit; done

format-check:
	$(CLANG_FORMAT) --dry-run --Werror src/main.c $(DIAGNOSTICS) $(wildcard src/diagnostics/*.h tests/diagnostics/*.[ch])
	python3 scripts/check-format.py
