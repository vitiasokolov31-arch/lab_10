CC      ?= gcc
CFLAGS  = -Wall -Wextra -std=c11 -O2
TARGET  = wordle
SRC     = main.c ui.c check.c dict.c stats.c
OBJ     = $(SRC:.c=.o)
HDR     = types.h dict.h check.h stats.h ui.h

.PHONY: all run test clean

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

%.o: %.c $(HDR)
	$(CC) $(CFLAGS) -c $< -o $@

run: all
	./$(TARGET)

test: test_check.c check.c dict.c $(HDR)
	$(CC) $(CFLAGS) -o test_check test_check.c check.c dict.c
	./test_check

clean:
	rm -f $(OBJ) $(TARGET) test_check
