CXX ?= g++
CXXFLAGS ?= -O2 -std=c++17 -Wall -Wextra -march=native
SRC = src/main.cpp src/instance.cpp src/localsearch.cpp
HDR = $(wildcard src/*.hpp)

retraso: $(SRC) $(HDR)
	$(CXX) $(CXXFLAGS) -o $@ $(SRC)

test: retraso
	./retraso --selftest
	python3 -I scripts/test_exacto.py

clean:
	rm -f retraso

.PHONY: test clean
