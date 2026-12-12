# Tests and the screenshot renderer for the session core.
# Needs a C++17 compiler and Python 3. The full screenshot also needs rsvg-convert.

CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wshadow -Werror
BUILD := build

.PHONY: test screenshot clean

BARS ?= data/es-5m.csv
SCREENSHOT := ../../docs/images/screenshot.png

test: $(BUILD)/tests $(BUILD)/render
	$(BUILD)/tests
	python3 visual.py $(BUILD)

# Fetch bars first, for example:
#   python3 fetch_bars.py ES=F 2026-12-07T15:00 2026-12-09T06:55 data/es-5m.csv
screenshot: $(BUILD)/render $(BARS)
	./$(BUILD)/render $(BARS) $(BUILD)/screenshot.svg
	@mkdir -p $(dir $(SCREENSHOT))
	rsvg-convert -w 2400 $(BUILD)/screenshot.svg -o $(SCREENSHOT)

$(BUILD)/tests: tests.cpp zones.h sierrachart.h ../../CS-Market-Sessions.cpp
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -I. -o $@ tests.cpp

$(BUILD)/render: render.cpp zones.h sierrachart.h ../../CS-Market-Sessions.cpp
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -I. -o $@ render.cpp

clean:
	rm -rf $(BUILD)
