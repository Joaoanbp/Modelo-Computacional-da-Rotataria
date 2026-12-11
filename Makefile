# Simulador de rotatória - Programação Concorrente 2026/2
#
#   make            compila otimizado em build/release/rotatoria
#   make debug      compila com símbolos (-g3 -O0) em build/debug/rotatoria
#   make tsan       compila com ThreadSanitizer em build/tsan/rotatoria
#   make run        compila e roda: make run ARGS="maps/demo.rmap"
#   make deps       baixa e compila a raylib em third_party/ (o make já faz isso se faltar)
#   make package    gera o .zip de entrega: make package MATRICULAS="111 222 333"
#   make clean      apaga build/
#
# Não precisa listar os .cpp aqui: tudo que está em src/ é compilado.

MODE  ?= release
ARGS  ?= maps/demo.rmap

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

# O ncurses é opcional. Se estiver instalado, HAVE_NCURSES fica definido no código.
ifeq ($(shell pkg-config --exists ncurses && echo sim),sim)
  CXXFLAGS += -DHAVE_NCURSES $(shell pkg-config --cflags ncurses)
  LDLIBS   += $(shell pkg-config --libs ncurses)
endif

# A raylib é baixada e compilada em third_party/ no primeiro "make".
RAYLIB_TAG := 5.5
RAYLIB_DIR := third_party/raylib
RAYLIB_LIB := $(RAYLIB_DIR)/src/libraylib.a
CXXFLAGS   += -isystem $(RAYLIB_DIR)/src
LDLIBS     += $(RAYLIB_LIB) -lGL -lm -ldl -lrt -lX11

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

$(BUILD)/%.o: %.cpp | $(RAYLIB_LIB)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(BIN)
	./$(BIN) $(ARGS)

deps: $(RAYLIB_LIB)

$(RAYLIB_LIB):
	@test -d $(RAYLIB_DIR) || git clone --depth 1 --branch $(RAYLIB_TAG) https://github.com/raysan5/raylib.git $(RAYLIB_DIR)
	$(MAKE) -C $(RAYLIB_DIR)/src PLATFORM=PLATFORM_DESKTOP

package:
	./scripts/package.sh $(MATRICULAS)

clean:
	rm -rf build

-include $(OBJ:.o=.d)
