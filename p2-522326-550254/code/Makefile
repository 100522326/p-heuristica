CXX      ?= g++
CXXFLAGS ?= -std=c++23 -O2 -Wall -Wextra -Wpedantic
LDFLAGS  ?= -pthread

SRC := $(wildcard src/*.cpp)
BIN := app

$(BIN): $(SRC) $(wildcard include/*.hpp)
	$(CXX) $(CXXFLAGS) $(SRC) -o $@ $(LDFLAGS)

clean:
	rm -f $(BIN)

.PHONY: clean
