CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -O2

LIB_SRC = src/Ticket.cpp src/TicketQueue.cpp src/ActionStack.cpp src/HelpDesk.cpp src/Simulation.cpp

all: helpdesk

helpdesk: $(LIB_SRC) src/main.cpp src/*.h
	$(CXX) $(CXXFLAGS) -o $@ $(LIB_SRC) src/main.cpp

tests/run_tests: $(LIB_SRC) tests/test_main.cpp src/*.h
	$(CXX) $(CXXFLAGS) -Isrc -o $@ $(LIB_SRC) tests/test_main.cpp

test: tests/run_tests
	./tests/run_tests

simulate: helpdesk
	./helpdesk --simulate data/day1.csv

clean:
	rm -f helpdesk helpdesk.exe tests/run_tests tests/run_tests.exe

.PHONY: all test simulate clean
