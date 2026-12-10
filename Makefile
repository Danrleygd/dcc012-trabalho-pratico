CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude
TARGET   := programa

SRC_DIR  := src
OBJ_DIR  := build

SRCS     := $(wildcard $(SRC_DIR)/*.cpp)
OBJS     := $(patsubst $(SRC_DIR)/%.cpp,$(OBJ_DIR)/%.o,$(SRCS))

LIB_SRCS := $(filter-out $(SRC_DIR)/main.cpp,$(SRCS))
LIB_OBJS := $(patsubst $(SRC_DIR)/%.cpp,$(OBJ_DIR)/%.o,$(LIB_SRCS))

.PHONY: all clean test

all: $(TARGET)

test: $(LIB_OBJS) tests/test_suite.cpp
	$(CXX) $(CXXFLAGS) tests/test_suite.cpp $(LIB_OBJS) -o test_suite
	./test_suite

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

clean:
	rm -rf $(OBJ_DIR) $(TARGET) test_suite
