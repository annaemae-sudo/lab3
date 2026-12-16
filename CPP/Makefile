CXX ?= g++
PYTHON ?= python3
GCOV ?= gcov
GCOVR ?= gcovr
REPORTS := ../reports/cpp
CPPFLAGS := -I.
WARN := -Wall -Wextra -Wpedantic -Werror
CXXFLAGS := -std=c++17 $(WARN)
SOURCES := $(wildcard structures/*.cpp storage/*.cpp)
HEADERS := $(wildcard structures/*.h storage/*.h tests/*.h)
TESTS := $(wildcard tests/*.cpp)
GTEST ?= 1
BUILD := build/local
TEST_FLAGS :=
TEST_LIBS :=
ifeq ($(GTEST),1)
BUILD := build/gtest
TEST_FLAGS := -DUSE_GTEST
TEST_LIBS := -lgtest -pthread
endif
OBJECTS := $(patsubst %.cpp,$(BUILD)/%.o,$(SOURCES))
TEST_OBJECTS := $(patsubst %.cpp,$(BUILD)/%.o,$(TESTS))
.DEFAULT_GOAL := all
.PHONY: all test coverage coverage-gcovr benchmark lint lint-cppcheck sanitize clean test-gtest coverage-gtest

all: build/lr3
build/lr3: app/main.cpp $(SOURCES) $(HEADERS)
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -O2 $(SOURCES) app/main.cpp -o $@

$(BUILD)/%.o: %.cpp $(HEADERS)
	mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(TEST_FLAGS) -g -O0 --coverage -c $< -o $@

$(BUILD)/test: $(OBJECTS) $(TEST_OBJECTS)
	$(CXX) --coverage $^ $(TEST_LIBS) -o $@

test: $(BUILD)/test
	mkdir -p $(REPORTS)
	./$(BUILD)/test > $(REPORTS)/test-results.txt
	cat $(REPORTS)/test-results.txt

test-gtest:
	$(MAKE) GTEST=1 test

coverage: $(BUILD)/test
	mkdir -p $(REPORTS)/coverage
	find $(BUILD) -name '*.gcda' -delete
	./$(BUILD)/test > $(REPORTS)/test-results.txt
	cat $(REPORTS)/test-results.txt
	$(PYTHON) scripts/coverage.py $(BUILD) --gcov $(GCOV) --min 85

coverage-gtest:
	$(MAKE) GTEST=1 coverage

coverage-gcovr: $(BUILD)/test
	mkdir -p $(REPORTS)/gcovr
	find $(BUILD) -name '*.gcda' -delete
	./$(BUILD)/test > $(REPORTS)/test-results-gtest.txt
	cat $(REPORTS)/test-results-gtest.txt
	$(GCOVR) --root . --filter 'structures/|storage/' --html-details $(REPORTS)/gcovr/index.html --print-summary --fail-under-line 85 $(BUILD)

build/benchmark: app/benchmark.cpp $(SOURCES) $(HEADERS)
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -O2 $(SOURCES) app/benchmark.cpp -o $@

benchmark: build/benchmark
	mkdir -p $(REPORTS)
	./build/benchmark > $(REPORTS)/benchmark.csv
	cat $(REPORTS)/benchmark.csv

lint:
	mkdir -p $(REPORTS)
	$(PYTHON) scripts/lint.py > $(REPORTS)/lint.txt
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -fsyntax-only $(SOURCES) app/main.cpp app/benchmark.cpp $(TESTS) >> $(REPORTS)/lint.txt 2>&1
	echo "Compiler diagnostics: clean" >> $(REPORTS)/lint.txt
	cat $(REPORTS)/lint.txt

lint-cppcheck:
	cppcheck --enable=warning,style,performance,portability --std=c++17 --error-exitcode=1 -I. structures storage app

sanitize:
	mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined $(SOURCES) $(TESTS) -o build/test-sanitize
	./build/test-sanitize

clean:
	rm -rf build
