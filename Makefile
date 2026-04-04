CC = gcc
CFLAGS = -Wall -Wextra -Iinclude
SRC = src/board.c src/movegen.c src/eval.c src/search.c src/interface.c main.c
OBJ = $(SRC:.c=.o)
TARGET = chess.exe

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJ)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	del /Q $(OBJ) $(TARGET)