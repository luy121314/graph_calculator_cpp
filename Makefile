CXX ?= g++
PKG_CONFIG ?= pkg-config
CXXFLAGS ?= -O2 -Wall -Wextra
RAYLIB_CFLAGS ?= $(shell $(PKG_CONFIG) --cflags raylib)
RAYLIB_LIBS ?= $(shell $(PKG_CONFIG) --libs raylib)

TARGET := bin/graph_calculator
SOURCES := $(shell find src -type f -name '*.cpp' | sort)
HEADERS := $(shell find src -type f \( -name '*.hpp' -o -name '*.h' \) | sort)

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS) Makefile | bin
	$(CXX) $(CPPFLAGS) -Isrc $(RAYLIB_CFLAGS) $(CXXFLAGS) -std=c++17 $(SOURCES) $(LDFLAGS) -o $@ $(RAYLIB_LIBS) $(LDLIBS)

bin:
	mkdir -p $@

run: $(TARGET)
	./$(TARGET)

clean:
	$(RM) $(TARGET)
