NAME := inkling
CXX  := g++

SRC_DIRS    := src
INCLUDE_DIR := include
LIB_DIR     := lib
BUILD_DIR   := bin
NFD_DIR     := third_party/nfd/src

OS := $(shell uname -s)

ifeq ($(OS),Linux)
  NFD_SRC         := $(NFD_DIR)/nfd_gtk.cpp
  PLATFORM_CFLAGS := $(shell pkg-config --cflags gtk+-3.0)
  LIB_PATHS       := -L$(LIB_DIR)
  PLATFORM_LIBS   := $(shell pkg-config --libs gtk+-3.0) -lGL -lm -lpthread -ldl -lrt -lX11
else ifeq ($(OS),Darwin)
  # UNTESTED
  NFD_SRC         := $(NFD_DIR)/nfd_cocoa.m
  PLATFORM_LIBS   := -framework AppKit -framework UniformTypeIdentifiers -framework Cocoa -framework OpenGL -framework IOKit
else
  # UNTESTED (MSYS2 / MinGW)
  NFD_SRC         := $(NFD_DIR)/nfd_win.cpp
  PLATFORM_LIBS   := -lole32 -luuid -lshell32 -lopengl32 -lgdi32 -lwinmm
endif

SRC := $(wildcard $(SRC_DIRS)/*.cpp) $(NFD_SRC)
OBJ := $(SRC:%=$(BUILD_DIR)/%.o)

BINARY := $(BUILD_DIR)/$(NAME)

CFLAGS      := -Wall -Wextra -std=c++17
DEBUG_FLAGS := -g -fsanitize=address

$(BINARY): $(OBJ)
	$(CXX) $(OBJ) -o $@ $(LIB_PATHS) -lraylib $(PLATFORM_LIBS) $(DEBUG_FLAGS)

$(BUILD_DIR)/%.cpp.o: %.cpp
	mkdir -p $(dir $@)
	$(CXX) $(CFLAGS) $(DEBUG_FLAGS) -I$(INCLUDE_DIR) -I$(NFD_DIR)/include $(PLATFORM_CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.m.o: %.m
	mkdir -p $(dir $@)
	$(CXX) -x objective-c++ -I$(NFD_DIR)/include -c $< -o $@

run: $(BINARY)
	ASAN_OPTIONS=detect_leaks=0 $(BINARY)

clean:
	rm -rf $(BUILD_DIR)/src $(BUILD_DIR)/third_party $(BINARY)

.PHONY: run clean
