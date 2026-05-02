G++ = g++
SRC = main.cpp ./src/SQL.cpp ./src/Table.cpp

all:
	$(G++) $(SRC) -o sql

run:
	./sql

clean:
	rm -rf sql
