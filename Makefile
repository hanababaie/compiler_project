CXX      = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -O2
SRC      = AST.cpp ASTPrinter.cpp Lexer.cpp Parser.cpp TypeChecker.cpp main.cpp

.PHONY: test grammar crosscheck clean

#the compiler(all the sources are in this folder)
minic: $(SRC) $(wildcard *.h)
	$(CXX) $(CXXFLAGS) -o $@ $(SRC)

#the test runner that reads a test-suite text(see test_main.cpp)
runner: test_main.cpp AST.cpp ASTPrinter.cpp Lexer.cpp Parser.cpp TypeChecker.cpp $(wildcard *.h)
	$(CXX) $(CXXFLAGS) -o $@ test_main.cpp AST.cpp ASTPrinter.cpp Lexer.cpp Parser.cpp TypeChecker.cpp

# run every program in tests/ and check the expected kind of result
test: minic
	bash tests/run_suite.sh ./minic

#regenerate FIRST/FOLLOW and the LL(1) parse table from grammar/minic_ll1.txt
grammar:
	python3 tools/ll1_analyzer.py grammar/minic_ll1.txt --markdown docs/ll1_tables.md --csv docs/ll1_parse_table.csv

#check that the documented grammar and the hand-written parser accept the same language
crosscheck: minic
	python3 tools/crosscheck.py ./minic 2000

clean:
	rm -f minic runner minic.exe
