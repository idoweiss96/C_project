# Makefile for Assembler project
# Uses gcc with -Wall -ansi -pedantic as required by the course

CC = gcc
CFLAGS = -Wall -ansi -pedantic

# Source files
SRCS = main.c symbol_table.c first_pass.c second_pass.c utils.c pre_assembler.c
OBJS = $(SRCS:.c=.o)
TARGET = assembler

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET) $(TARGET).exe
