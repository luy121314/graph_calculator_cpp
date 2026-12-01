CXX ?= c++
PKG_CONFIG ?= pkg-config
CPPFLAGS += -Isrc
CXXFLAGS ?= -O2 -g
CXXFLAGS += -std=c++17 -Wall -Wextra -Wpedantic

CORE := src/core/expressao.cpp src/core/avaliador.cpp src/numeric/amostragem.cpp
GUI := src/main.cpp src/ui/calculadora.cpp src/ui/teclado.cpp src/plot/matrix_image.cpp
CLI := src/numeric/calculo_dots.cpp
CORE_OBJ := $(CORE:src/%.cpp=bin/obj/%.o)
GUI_OBJ := $(GUI:src/%.cpp=bin/obj/%.o)
CLI_OBJ := $(CLI:src/%.cpp=bin/obj/%.o)
RAYLIB_CFLAGS = $(shell $(PKG_CONFIG) --cflags raylib)
RAYLIB_LIBS = $(shell $(PKG_CONFIG) --libs raylib)

.PHONY: all
all: bin/graph_calculator bin/calculo_dots

bin/graph_calculator: $(GUI_OBJ) $(CORE_OBJ)
	$(CXX) $(LDFLAGS) $^ $(RAYLIB_LIBS) $(LDLIBS) -o $@

bin/calculo_dots: $(CLI_OBJ) $(CORE_OBJ)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

$(GUI_OBJ): CPPFLAGS += $(RAYLIB_CFLAGS)
bin/obj/%.o: src/%.cpp
	@mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

-include $(CORE_OBJ:.o=.d) $(GUI_OBJ:.o=.d) $(CLI_OBJ:.o=.d)
