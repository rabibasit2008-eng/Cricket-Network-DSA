CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -g -fsanitize=address,undefined
LIB      := $(filter-out src/main.cpp,$(wildcard src/*.cpp))
HDR      := $(wildcard src/*.h)
TESTS    := test_linkedlist test_hashtable test_graph test_queue test_heap test_loader integration_test

.PHONY: build test stl-check bench clean

build: cricket

cricket: $(wildcard src/*.cpp) $(HDR)
	$(CXX) $(CXXFLAGS) src/*.cpp -o cricket

# every test links all of src/ except main.cpp (only one main per binary)
build/%: tests/%.cpp $(LIB) $(HDR)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $< $(LIB) -o $@

test: $(addprefix build/,$(TESTS))
	@for t in $(TESTS); do echo "== $$t"; ./build/$$t || exit 1; done

STL_TYPES := vector|list|forward_list|deque|stack|queue|priority_queue|map|multimap|unordered_map|unordered_multimap|set|multiset|unordered_set|unordered_multiset|array|bitset|valarray|flat_map|flat_set|span
STL_HDRS  := vector|list|forward_list|deque|stack|queue|map|unordered_map|set|unordered_set|array|bitset|valarray|flat_map|flat_set|span

# must print nothing for Components 1-4
stl-check:
	@! grep -nE "std::($(STL_TYPES))\b" src/* \
	  && ! grep -nE "#include[[:space:]]*<($(STL_HDRS))>" src/* \
	  && echo "stl-check: clean"

# timing build: NO sanitizers, -O2
bench:
	@mkdir -p build
	$(CXX) -std=c++17 -O2 -Wall tools/generate_data.cpp -o build/generate_data
	$(CXX) -std=c++17 -O2 -Wall tools/benchmark.cpp src/LinkedList.cpp src/HashTable.cpp -o build/benchmark

clean:
	rm -rf build cricket cricket.exe tmp_loader_*.csv