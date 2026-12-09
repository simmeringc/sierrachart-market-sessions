# Tests and the screenshot renderer for the schedule core.
# Needs a C++17 compiler. The screenshot also needs Python 3 and rsvg-convert.

CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wshadow -Werror
BUILD := build

.PHONY: test screenshot clean

test: $(BUILD)/tests
	./$(BUILD)/tests

$(BUILD)/tests: tests.cpp zones.h sierrachart.h ../../CS-Market-Schedule.cpp
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -I. -o $@ tests.cpp

clean:
	rm -rf $(BUILD)
