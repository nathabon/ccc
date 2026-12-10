# MARK: Variables
CXX = c++
CXXFLAGS = -Wall -Wextra -std=c++20
CPPFLAGS = -Iinclude

GCC = gcc
GCCFLAGS = -S -O -fno-asynchronous-unwind-tables -fcf-protection=none -fsanitize=address

SRC = src
INC = include
BIN = bin
TEST = test


FILES = $(wildcard $(SRC)/*.cpp) $(wildcard $(SRC)/backend/*.cpp) $(wildcard $(SRC)/backend/*/*.cpp)
HEADERS = $(wildcard $(INC)*.hpp) $(wildcard $(SRC)/backend/*.hpp) $(wildcard $(SRC)/backend/*/*.hpp)
OBJECTS = $(patsubst $(SRC)/%.cpp,$(BIN)/%.o,$(FILES))


TARGET = ccc

CFILE ?= $(TEST)/main.c
GCC_ASM = $(CFILE:.c=.gcc.s)

TEST_SRC = $(wildcard $(TEST)/unit/test_*.cpp)
TEST_OBJECTS = $(patsubst $(TEST)/unit/%.cpp,$(BIN)/test/%.o,$(TEST_SRC))
TEST_BIN = $(BIN)/test_runner


# MARK: Build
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

# MARK: Tests
ARGS ?=

test-build: $(TARGET) $(TEST_BIN)

test: test-build
	./$(TEST_BIN) $(ARGS)

TEST_NAMES = lexer parser emitter e2e

$(addprefix test-,$(TEST_NAMES)): test-%: test-build
	./$(TEST_BIN) -sf="*test_$(*)*"

$(TEST_BIN): $(TEST_OBJECTS) $(APP_OBJECTS)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(BIN)/test/%.o: $(TEST)/unit/%.cpp $(HEADERS) include/doctest/doctest.h | $(BIN)/test
	$(CXX) $(CPPFLAGS) -Iinclude $(CXXFLAGS) -c $< -o $@

$(BIN)/test:
	mkdir -p $(BIN)/test


# MARK: Other
clean:
	rm -f $(OBJECTS) $(GCC_ASM)

fclean: clean
	rm -f $(TARGET)

re: fclean build

.PHONY: all build translate-gcc clean fclean re test, test-build, test-unit, test-e2e