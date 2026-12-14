BUILD_DIR ?= build-cmake
CMAKE_ARGS ?= -DCMAKE_BUILD_TYPE=Release

.PHONY: all hanoi gui check clean configure
all: hanoi

configure:
	cmake -S . -B "$(BUILD_DIR)" $(CMAKE_ARGS)

hanoi: configure
	cmake --build "$(BUILD_DIR)" --target hanoi
	cmake -E copy_if_different "$(BUILD_DIR)/hanoi" ./hanoi

gui:
	cmake -S . -B "$(BUILD_DIR)" $(CMAKE_ARGS) -DHANOI_BUILD_GUI=ON
	cmake --build "$(BUILD_DIR)" --target hanoi_gui

check: hanoi
	./hanoi --check

clean:
	if test -f "$(BUILD_DIR)/CMakeCache.txt"; then cmake --build "$(BUILD_DIR)" --target clean; fi
	$(RM) hanoi main.o hanoi.o solver.o storage.o auth.o main.d hanoi.d solver.d storage.d auth.d
