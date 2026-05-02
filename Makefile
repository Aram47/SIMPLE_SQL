G++ = g++
CXXFLAGS = -std=c++17 -Wall -Wextra
SRC = main.cpp ./src/SQL.cpp ./src/Table.cpp ./src/Persistence.cpp

all:
	$(G++) $(CXXFLAGS) $(SRC) -o sql

run:
	./sql

clean:
	rm -rf sql data/
