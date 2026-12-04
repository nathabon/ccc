CXX = c++
CXXFLAGS = -Wall -Wextra -std=c++17
CPPFLAGS = -Iinclude

GCC = gcc
GCCFLAGS = -S -O -fno-asynchronous-unwind-tables -fcf-protection=none

AS = as
LD = ld

SDKROOT = $(shell xcrun -sdk macosx --show-sdk-path)
LDFLAGS = -lSystem -syslibroot $(SDKROOT) -e _main -arch arm64

SRC = src
INC = include
BIN = bin
TEST = test

FILES = $(wildcard $(SRC)/*.cpp)
HEADERS = $(wildcard $(INC)/*.hpp)

OBJECTS = $(patsubst $(SRC)/%.cpp,$(BIN)/%.o,$(FILES))

TARGET = ccc
CCC = ./$(TARGET)

CFILE ?= $(TEST)/main.c
ASM = $(CFILE:.c=.s)
OBJ = $(CFILE:.c=.o)
EXEC = $(CFILE:.c=)

GCC_ASM = $(CFILE:.c=.gcc.s)
CCC_ASM = $(CFILE:.c=.s)

# C++ project
all: build

build: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(BIN)/%.o: $(SRC)/%.cpp $(HEADERS) | $(BIN)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BIN):
	mkdir -p $(BIN)

translate-gcc: $(GCC_ASM)

$(GCC_ASM): $(CFILE)
	$(GCC) $(GCCFLAGS) $< -o $@

translate-ccc: $(CCC_ASM)

$(CCC_ASM): $(CFILE)
	$(CCC) $< -o $@

prep: 

# Assemble .s to .o
assemble: $(OBJ)

$(OBJ): $(ASM)
	$(AS) $< -o $@

# Link .o to executable
link: $(EXEC)

$(EXEC): $(OBJ)
	$(LD) $< -o $@ $(LDFLAGS)

# Run the custom compiler pipeline
test-compiler: translate-ccc assemble link
	./$(EXEC)

clean:
	rm -f $(OBJECTS)
	rm -f $(ASM) $(OBJ)

fclean: clean
	rm -f $(TARGET) $(EXEC)

re: fclean build

.PHONY: all build translate-gcc translate-ccc assemble link \
        test-compiler clean fclean re
