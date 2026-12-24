CXXFLAGS = -std=c++20 -Wall -Wextra -O2

chip8: chip8.cpp main.cpp chip8.hpp
	g++ $(CXXFLAGS) chip8.cpp main.cpp -o chip8 -lSDL2

tests: chip8.cpp tests.cpp chip8.hpp
	g++ $(CXXFLAGS) chip8.cpp tests.cpp -o tests

test: tests
	./tests

.PHONY: test
