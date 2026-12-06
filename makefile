CXX = c++
CXXFLAGS = -Wall -Wextra -std=c++20
CPPFLAGS = -Iinclude

GCC = gcc
GCCFLAGS = -S -O -fno-asynchronous-unwind-tables -fcf-protection=none

SRC = src
INC = include
BIN = bin
TEST = test

FILES = $(wildcard $(SRC)/*.cpp)
HEADERS = $(wildcard $(INC)/*.hpp)
OBJECTS = $(patsubst $(SRC)/%.cpp,$(BIN)/%.o,$(FILES))

TARGET = ccc

CFILE ?= $(TEST)/main.c
GCC_ASM = $(CFILE:.c=.gcc.s)

all: build

build: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(BIN)/%.o: $(SRC)/%.cpp $(HEADERS) | $(BIN)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BIN):
	mkdir -p $(BIN)

# Reference output from the system compiler, to compare with ccc
translate-gcc: $(GCC_ASM)

$(GCC_ASM): $(CFILE)
	$(GCC) $(GCCFLAGS) $< -o $@

clean:
	rm -f $(OBJECTS) $(GCC_ASM)

fclean: clean
	rm -f $(TARGET)

re: fclean build

.PHONY: all build translate-gcc clean fclean re