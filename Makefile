CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Iinclude

SRC = src/Application.cpp  \
      src/Config.cpp        \
      src/CSVReader.cpp     \
      src/ExecutionEngine.cpp \
      src/Logger.cpp        \
      src/MarketData.cpp    \
      src/PerformanceAnalyzer.cpp \
      src/Portfolio.cpp     \
      src/ReportGenerator.cpp \
      src/BuyHoldStrategy.cpp \
      src/SMAStrategy.cpp   \
      src/EMAStrategy.cpp

all: tradesim

tradesim: src/main.cpp $(SRC)
	$(CXX) $(CXXFLAGS) -o tradesim src/main.cpp $(SRC)

tests: tests/run_tests.cpp $(SRC)
	$(CXX) $(CXXFLAGS) -o run_tests tests/run_tests.cpp $(SRC)

clean:
	rm -f tradesim run_tests

.PHONY: all tests clean
