# Builds the search engine, unit tests, and benchmark tools. Run "make help" for the list of targets.
CXX ?= g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -Isrc
LIB_SRC = $(filter-out src/main.cpp,$(wildcard src/*.cpp))
HEADERS = $(wildcard src/*.h)
TESTS = test_hash test_index test_search test_linear test_saveload
TOOLS = benchmark time_saveload generate_data

.PHONY: all tests test tools data bench clean help

all: searchengine

searchengine: src/main.cpp $(LIB_SRC) $(HEADERS)
	$(CXX) $(CXXFLAGS) src/main.cpp $(LIB_SRC) -o $@

tests: $(TESTS)

test_%: tests/test_%.cpp $(LIB_SRC) $(HEADERS)
	$(CXX) $(CXXFLAGS) $< $(LIB_SRC) -o $@

test: tests
	@fails=0; \
	for t in $(TESTS); do \
	    echo "== $$t"; \
	    ./$$t > $$t.out; cat $$t.out; \
	    if grep -q "FAIL" $$t.out; then fails=1; fi; \
	    rm -f $$t.out; \
	done; \
	if [ $$fails -eq 0 ]; then echo "All tests passed."; else echo "Some tests FAILED."; exit 1; fi

tools: $(TOOLS)

benchmark: tools/benchmark.cpp $(LIB_SRC) $(HEADERS)
	$(CXX) $(CXXFLAGS) $< $(LIB_SRC) -o $@

time_saveload: tools/time_saveload.cpp $(LIB_SRC) $(HEADERS)
	$(CXX) $(CXXFLAGS) $< $(LIB_SRC) -o $@

generate_data: tools/generate_data.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

data: data/sample_50000.txt

data/sample_50000.txt: generate_data
	./generate_data 50000 $@

bench: benchmark time_saveload data/sample_50000.txt
	mkdir -p results
	./benchmark data/sample_50000.txt | tee results/benchmark_output.txt
	./time_saveload data/sample_5000.txt results/saveload_5000.csv
	./time_saveload data/sample_50000.txt results/saveload_50000.csv

clean:
	rm -f searchengine $(TESTS) $(TOOLS) *.exe tmp_index_*.txt

help:
	@echo "make            build the search engine (./searchengine)"
	@echo "make test       build and run all unit tests"
	@echo "make tools      build the benchmark, timing, and data generator programs"
	@echo "make data       generate data/sample_50000.txt (fixed seed)"
	@echo "make bench      regenerate every file in results/"
	@echo "make clean      remove compiled programs and temporary files"