# myBigChars/Makefile

AR = ar
ARFLAGS = rcs
CC = gcc
CFLAGS = -Wall -Wextra -I../include

SRC = main.c
OBJ = $(SRC:.c=.o)
TARGET = libmyBigChars.a

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJ)
	$(AR) $(ARFLAGS) $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)
