CXX      = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -O2
SRC      = $(wildcard src/*.cpp)

.PHONY: test grammar crosscheck crosscheck_cfg clean

minic: $(SRC) $(wildcard src/*.h)
	$(CXX) $(CXXFLAGS) -o $@ $(SRC)

test: minic
	sh tests/run_tests.sh ./minic

# re-generate FIRST/FOLLOW and the LL(1) parse table from grammar/minic_ll1.txt
grammar:
	python3 tools/ll1_analyzer.py grammar/minic_ll1.txt --markdown docs/ll1_tables.md --csv docs/ll1_parse_table.csv

# check that the documented grammar and the hand-written parser accept the same language
crosscheck: minic
	python3 tools/crosscheck.py ./minic 2000

# same check for the readable left-recursive grammar (Earley recognizer)
crosscheck_cfg: minic
	python3 tools/crosscheck_cfg.py ./minic 1000

ast_test: tests/ast/ast_test.cpp src/AST.cpp src/ASTPrinter.cpp $(wildcard src/*.h)
	$(CXX) $(CXXFLAGS) -o $@ tests/ast/ast_test.cpp src/AST.cpp src/ASTPrinter.cpp

clean:
	rm -f minic ast_test
