# The launcher on the Mac. IMGUI: a copy of Dear ImGui 1.92.5 (tools/get_deps.sh fetches it).
#   make            -> build/preview, which draws the launcher's pages into pictures
#   make test       -> its checks
IMGUI ?= build/imgui
CXXFLAGS := -std=c++20 -O2 -Wall -Wextra -Werror -isystem $(IMGUI)
PARTS := ui
IMGUI_OBJ := $(patsubst %,build/%.o,imgui imgui_draw imgui_tables imgui_widgets)
OBJ := $(PARTS:%=build/%.o) $(IMGUI_OBJ)

all: build/preview build/test_launcher build/test_console

build/preview: build/preview.o $(OBJ)
	$(CXX) $^ -o $@
build/test_launcher: build/test_launcher.o $(OBJ)
	$(CXX) $^ -o $@
build/test_console: build/test_console.o $(OBJ)
	$(CXX) $^ -o $@
build/test_console.o: console/main.cpp console/heap.cpp console/heap.hpp
$(IMGUI_OBJ): build/%.o: $(IMGUI)/%.cpp | build
	$(CXX) -std=c++20 -O2 -w -c $< -o $@
build/%.o: %.cpp $(wildcard *.hpp) ../src/handoff.h | build
	$(CXX) $(CXXFLAGS) -c $< -o $@
build/test_%.o: ../test/launcher/test_%.cpp $(wildcard *.hpp) ../src/handoff.h | build
	$(CXX) $(CXXFLAGS) -I. -c $< -o $@
build:
	mkdir -p $@

test: all
	build/test_launcher fonts ../src/rdr2-ps5-port.elf
	rm -rf build/app0 && mkdir -p build/app0/assets && cp fonts/* ../src/rdr2-ps5-port.elf build/app0/assets/
	build/test_console
	build/test_console artwork
	build/test_console artwork # it is there from the start now
	rm build/app0/assets/game1.pic
	cp game/start build/app0/assets/ && build/test_console game && build/test_console triangle && build/test_console late; end=$$?; rm build/app0/assets/start; exit $$end

clean:
	rm -f build/*.o build/preview build/test_launcher

.PHONY: all test clean
