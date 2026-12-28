# Make build for start_up.
# -MMD: generate a .d dependency file alongside each .o, listing user-header prerequisites.
# -MP: add phony targets for those headers so make does not fail when a header is removed/renamed.
# The generated .d files are included via -include $(DEP) for automatic incremental rebuilds.
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -Iinclude
BUILD_DIR = build-make
BIN_DIR = bin

SRC = src/SimpleSexpr.cpp src/Parser.cpp src/Counter.cpp
OBJ = $(SRC:src/%.cpp=$(BUILD_DIR)/%.o)
DEP = $(OBJ:.o=.d)

.PHONY: all test clean

all: $(BIN_DIR)/Count

$(BIN_DIR)/Count: $(OBJ) $(BUILD_DIR)/Count.o | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(BIN_DIR)/test_count: $(OBJ) $(BUILD_DIR)/test_count.o | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(BUILD_DIR)/%.o: src/%.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -MMD -MP -c -o $@ $<

$(BUILD_DIR)/Count.o: src/Count.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -MMD -MP -c -o $@ $<

$(BUILD_DIR)/test_count.o: tests/test_count.cpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -MMD -MP -c -o $@ $<

test: $(BIN_DIR)/test_count $(BIN_DIR)/Count
	$(BIN_DIR)/test_count
	./tests/run_fixtures.sh $(BIN_DIR)/Count

$(BUILD_DIR) $(BIN_DIR):
	mkdir -p $@

clean:
	rm -rf $(BUILD_DIR)
	rm -f $(BIN_DIR)/Count $(BIN_DIR)/test_count

-include $(DEP)
