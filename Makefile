# Linux / macOS / lab machines:  make && make test
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -pedantic
INC      := -Iengine/include
SRC      := $(wildcard engine/src/*.cpp)
HDR      := $(wildcard engine/include/*.h engine/include/ds/*.h)

all: build/enroll build/ds_tests

build/enroll: $(SRC) $(HDR)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $(INC) $(SRC) -o $@

build/ds_tests: tests/ds_tests.cpp $(HDR)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $(INC) tests/ds_tests.cpp -o $@

test: all
	python3 tests/run_tests.py

clean:
	rm -rf build

.PHONY: all test clean
