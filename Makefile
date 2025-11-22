FLAGS=-Wall -Wextra -g

OBJ=obj
BIN=bin
SRC=src
INC=include





$(BIN)/main: $(OBJ)/main.o $(OBJ)/echiquier.o $(OBJ)/jeu.o $(OBJ)/piece.o
	g++ -o $@ $^ $(FLAGS) -I$(INC)
	mv $(BIN)/main $(BIN)/echecs

$(OBJ)/main.o: $(SRC)/main.cpp $(INC)/echiquier.h
	g++ $(FLAGS) -o $@ -c $< -I$(INC)

$(OBJ)/echiquier.o: $(SRC)/echiquier.cpp $(INC)/echiquier.h
	g++ $(FLAGS) -o $@ -c $< -I$(INC)

$(OBJ)/jeu.o: $(SRC)/jeu.cpp $(INC)/jeu.h
	g++ $(FLAGS) -o $@ -c $< -I$(INC)

$(OBJ)/piece.o: $(SRC)/piece.cpp $(INC)/piece.h
	g++ $(FLAGS) -o $@ -c $< -I$(INC)



.PHONY: clean
clean:
	rm -f $(OBJ)/*
	rm -f $(BIN)/*

