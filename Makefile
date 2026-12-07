# Compilation standard
CC = gcc

# Flags de compilation
CFLAGS_VIBES = -Wall -Wextra -MMD $(shell pkg-config --cflags glib-2.0 gtk+-3.0)
CFLAGS_TEST = -Wall -Wextra -MMD $(shell pkg-config --cflags glib-2.0)

# Libs
LDFLAGS = -L/usr/local/lib -L/usr/lib
LIBS_VIBES = -ljack -lm -lfftw3 $(shell pkg-config --libs glib-2.0 gtk+-3.0)
LIBS_TEST = -lcmocka -ljack -lm -lfftw3 $(shell pkg-config --libs glib-2.0)

# Debug option
DEBUG = no
ifeq ($(DEBUG),yes)
	CFLAGS_VIBES += -g
	CFLAGS_TEST += -g
endif

# Fichiers et exécutable test
SRC_TEST = ./src/model/test.c ./src/model/fft_self.c ./src/model/fft.c ./src/model/jack_control.c
EXEC_TEST = tests

# Fichiers et exécutable vibes
SRC_VIBES = ./src/model/fft.c ./src/model/fft_self.c ./src/model/jack_control.c ./src/frontend/app.c ./src/main.c
EXEC_VIBES = vibes


#OBJS_TEST = ./src/build/test/fft_self.o ./src/build/test/fft.o ./src/build/test/jack_control.o ./src/build/test/test.o
#OBJS_VIBES = ./src/build/vibes/fft.o ./src/build/vibes/fft_self.o ./src/build/vibes/jack_control.o ./src/build/vibes/app.o ./src/build/vibes/main.o
SRC_DIR = ./src
BUILD_DIR_TESTS = ./build/test
BUILD_DIR_VIBES = ./build/vibes
OBJS_TEST = $(patsubst $(SRC_DIR)/%.c, $(BUILD_DIR_TESTS)/%.o, $(SRC_TEST))
OBJS_VIBES = $(patsubst $(SRC_DIR)/%.c, $(BUILD_DIR_VIBES)/%.o, $(SRC_VIBES))


all: $(EXEC_VIBES)

$(EXEC_TEST): $(OBJS_TEST)
	$(CC) $(LDFLAGS) $^ $(LIBS_TEST) -Wl,--wrap=jack_port_get_buffer -Wl,--wrap=jack_get_buffer_size -Wl,--wrap=jack_port_register -o $@

$(EXEC_VIBES): $(OBJS_VIBES)
	$(CC) $(LDFLAGS) $^ -o $(EXEC_VIBES) $(LIBS_VIBES)

# Build pour les fichiers du test
$(BUILD_DIR_TESTS)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS_TEST) -c $< -o $@

# Build pour l'app

$(BUILD_DIR_VIBES)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS_VIBES) -c $< -o $@


# Test avec couverture
run_test: CFLAGS_TEST += -coverage
run_test: LIBS_TEST += -coverage
run_test: $(EXEC_TEST)
	./$(EXEC_TEST); \
	lcov --capture --directory . --output-file coverage.info ; \
	genhtml coverage.info --output-directory out ; \
	valgrind ./$(EXEC_TEST)

# Nettoyage
clean:
	rm -f $(EXEC_TEST) $(EXEC_VIBES) coverage.info
	rm -rf out build

# Inclusion des dépendances générées
-include $(wildcard $(BUILD_DIR_TESTS)*.d)
-include $(wildcard $(BUILD_DIR_VIBES)*.d)
