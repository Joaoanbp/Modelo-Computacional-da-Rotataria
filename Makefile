# Simulador de rotatória - Programação Concorrente 2026/2
#
#   make            compila otimizado em build/release/rotatoria
#   make debug      compila com símbolos (-g3 -O0) em build/debug/rotatoria
#   make tsan       compila com ThreadSanitizer em build/tsan/rotatoria
#   make run        compila e roda: make run ARGS="config/light.ini"
#   make deps       baixa e compila a raylib (opcional) em third_party/
#   make package    gera o .zip de entrega: make package MATRICULAS="111 222 333"
#   make clean      apaga build/
#
# Todo .cpp dentro de src/ entra no binário automaticamente.

MODE  ?= release
ARGS  ?= config/light.ini

BUILD := build/$(MODE)
BIN   := $(BUILD)/rotatoria

CXXFLAGS_release := -O2
CXXFLAGS_debug   := -g3 -O0
CXXFLAGS_tsan    := -g -O1 -fsanitize=thread
LDFLAGS_tsan     := -fsanitize=thread

CXXFLAGS += -std=c++20 -Wall -Wextra -Wpedantic -pthread -Isrc -MMD -MP $(CXXFLAGS_$(MODE))
LDFLAGS  += -pthread $(LDFLAGS_$(MODE))

SRC := $(shell find src -name '*.cpp')
OBJ := $(SRC:%.cpp=$(BUILD)/%.o)

# ncurses: disponível quando o pacote de desenvolvimento está instalado.
# O código pode testar #ifdef HAVE_NCURSES.
ifeq ($(shell pkg-config --exists ncurses && echo sim),sim)
  CXXFLAGS += -DHAVE_NCURSES $(shell pkg-config --cflags ncurses)
  LDLIBS   += $(shell pkg-config --libs ncurses)
endif

# raylib: disponível depois de "make deps". O código pode testar #ifdef HAVE_RAYLIB.
RAYLIB_TAG := 5.5
RAYLIB_DIR := third_party/raylib
RAYLIB_LIB := $(RAYLIB_DIR)/src/libraylib.a
ifneq ($(wildcard $(RAYLIB_LIB)),)
  CXXFLAGS += -DHAVE_RAYLIB -isystem $(RAYLIB_DIR)/src
  LDLIBS   += $(RAYLIB_LIB) -lGL -lm -ldl -lrt -lX11
endif

.PHONY: all debug tsan run deps package clean

all: $(BIN)

debug:
	$(MAKE) MODE=debug

tsan:
	$(MAKE) MODE=tsan

ifeq ($(strip $(SRC)),)
$(BIN):
	@echo "Ainda não há nenhum .cpp em src/. Veja o ROADMAP.md." >&2; false
else
$(BIN): $(OBJ)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@
endif

$(BUILD)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(BIN)
	./$(BIN) $(ARGS)

deps:
	@test -d $(RAYLIB_DIR) || git clone --depth 1 --branch $(RAYLIB_TAG) https://github.com/raysan5/raylib.git $(RAYLIB_DIR)
	$(MAKE) -C $(RAYLIB_DIR)/src PLATFORM=PLATFORM_DESKTOP
	rm -rf build

package:
	./scripts/package.sh $(MATRICULAS)

clean:
	rm -rf build

-include $(OBJ:.o=.d)
