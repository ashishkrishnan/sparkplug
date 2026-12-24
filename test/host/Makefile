# Host unit tests for the hardware-independent logic. No board or toolchain needed:
#   make -C test/host
CXX      ?= c++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wno-unused-variable -Wno-unused-const-variable
INCLUDES := -Ishim -I.
BUILD    := build
SOURCES  := main.cpp test_boot.cpp test_systemmanager.cpp test_wolpacket.cpp test_settings.cpp test_homepage.cpp test_setuppage.cpp test_status.cpp test_restart.cpp test_apiauth.cpp ../../src/boot/boot.cpp

.PHONY: test homepage clean
test: $(BUILD)/host_tests
	./$(BUILD)/host_tests

$(BUILD)/host_tests: $(SOURCES) $(wildcard *.h shim/*.h mocks/*.h) $(shell find ../../src -name '*.h')
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(SOURCES) -o $@

# Writes the homepage and setup page to build/ so they can be opened in a browser without a board.
homepage:
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) $(INCLUDES) render_homepage.cpp -o $(BUILD)/render_homepage
	./$(BUILD)/render_homepage > $(BUILD)/homepage.html
	./$(BUILD)/render_homepage setup > $(BUILD)/setup.html
	@echo $(BUILD)/homepage.html $(BUILD)/setup.html

clean:
	rm -rf $(BUILD)
