# Common layer of the parallel designs (C++17, header-only library in include/pm/).
# Arithmetic flags follow README.md, Section 5: no -ffast-math, no -march=native, -ffp-contract=off.
CXX      ?= g++
CXXFLAGS ?= -O2 -std=c++17 -ffp-contract=off -Wall -Wextra -Iinclude
CLRP_ROOT ?= ../external/clrp
JOBS ?= 4

BIN = bin/pm_verify bin/test_common
HDR = $(wildcard include/pm/*.hpp)

all: $(BIN)

bin/pm_verify: tools/pm_verify.cpp $(HDR)
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) -o $@ $<

bin/test_common: tests/test_common.cpp $(HDR)
	@mkdir -p bin
	$(CXX) $(CXXFLAGS) -o $@ $<

test: all
	bin/test_common $(CLRP_ROOT)

cross-check: all
	python3 -I tests/cross_check_engine.py --clrp-root $(CLRP_ROOT) --verify bin/pm_verify --jobs $(JOBS)

clean:
	rm -rf bin

.PHONY: all test cross-check clean
