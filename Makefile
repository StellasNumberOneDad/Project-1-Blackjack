# CSC/CIS 17C Project 1 - Blackjack
# Build:  make        Run:  make run        Clean:  make clean

CXX      ?= g++
CXXFLAGS ?= -std=c++11 -Wall -Wextra -pedantic -O2
SRC      := $(wildcard src/*.cpp)
OBJ      := $(patsubst src/%.cpp,build/%.o,$(SRC))
TARGET   := dist/blackjack

all: $(TARGET)

$(TARGET): $(OBJ)
	@mkdir -p dist
	$(CXX) $(CXXFLAGS) -o $@ $^

build/%.o: src/%.cpp src/*.h
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf build dist

.PHONY: all run clean