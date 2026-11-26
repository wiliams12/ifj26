# Project: Compiler implementation for IFJ26 imperative language
# File: Makefile
# Authors: Samuel Dinga (xdingas00)

# AI-Generated Segment (Gemini) / Prompt:
# "Prerob tento makefile tak, ze Makefile je mimo src zlozku a zdrojovy kod je v zlozke src"


CC = gcc
SRC_DIR = src
CFLAGS = -std=c11 -Wall -Wextra -pedantic -g -I$(SRC_DIR)

TARGET = ifj26

SRCS = $(SRC_DIR)/main.c \
       $(SRC_DIR)/scanner.c \
       $(SRC_DIR)/scanner_stack.c \
       $(SRC_DIR)/parser.c \
       $(SRC_DIR)/expression_parser.c \
       $(SRC_DIR)/parser_stack.c \
       $(SRC_DIR)/ast.c \
       $(SRC_DIR)/bst.c \
       $(SRC_DIR)/symtable.c \
       $(SRC_DIR)/semantic.c \
       $(SRC_DIR)/codegen.c

OBJS = $(SRCS:.c=.o)

.PHONY: all build clean

all: build

build: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(TARGET)

$(SRC_DIR)/main.o: $(SRC_DIR)/main.c $(SRC_DIR)/ast.h $(SRC_DIR)/codegen.h $(SRC_DIR)/error.h $(SRC_DIR)/parser.h $(SRC_DIR)/scanner.h $(SRC_DIR)/semantic.h $(SRC_DIR)/symtable.h $(SRC_DIR)/var_type.h
	$(CC) $(CFLAGS) -c $(SRC_DIR)/main.c -o $(SRC_DIR)/main.o

$(SRC_DIR)/scanner.o: $(SRC_DIR)/scanner.c $(SRC_DIR)/scanner.h $(SRC_DIR)/error.h $(SRC_DIR)/scanner_stack.h
	$(CC) $(CFLAGS) -c $(SRC_DIR)/scanner.c -o $(SRC_DIR)/scanner.o

$(SRC_DIR)/scanner_stack.o: $(SRC_DIR)/scanner_stack.c $(SRC_DIR)/scanner_stack.h
	$(CC) $(CFLAGS) -c $(SRC_DIR)/scanner_stack.c -o $(SRC_DIR)/scanner_stack.o

$(SRC_DIR)/parser.o: $(SRC_DIR)/parser.c $(SRC_DIR)/parser.h $(SRC_DIR)/scanner.h $(SRC_DIR)/error.h $(SRC_DIR)/ast.h $(SRC_DIR)/expression_parser.h $(SRC_DIR)/var_type.h
	$(CC) $(CFLAGS) -c $(SRC_DIR)/parser.c -o $(SRC_DIR)/parser.o

$(SRC_DIR)/expression_parser.o: $(SRC_DIR)/expression_parser.c $(SRC_DIR)/expression_parser.h $(SRC_DIR)/parser.h $(SRC_DIR)/ast.h $(SRC_DIR)/error.h $(SRC_DIR)/parser_stack.h $(SRC_DIR)/scanner.h $(SRC_DIR)/var_type.h
	$(CC) $(CFLAGS) -c $(SRC_DIR)/expression_parser.c -o $(SRC_DIR)/expression_parser.o

$(SRC_DIR)/parser_stack.o: $(SRC_DIR)/parser_stack.c $(SRC_DIR)/parser_stack.h $(SRC_DIR)/ast.h $(SRC_DIR)/scanner.h $(SRC_DIR)/error.h $(SRC_DIR)/var_type.h
	$(CC) $(CFLAGS) -c $(SRC_DIR)/parser_stack.c -o $(SRC_DIR)/parser_stack.o

$(SRC_DIR)/ast.o: $(SRC_DIR)/ast.c $(SRC_DIR)/ast.h $(SRC_DIR)/var_type.h $(SRC_DIR)/error.h $(SRC_DIR)/scanner.h
	$(CC) $(CFLAGS) -c $(SRC_DIR)/ast.c -o $(SRC_DIR)/ast.o

$(SRC_DIR)/bst.o: $(SRC_DIR)/bst.c $(SRC_DIR)/bst.h $(SRC_DIR)/error.h
	$(CC) $(CFLAGS) -c $(SRC_DIR)/bst.c -o $(SRC_DIR)/bst.o

$(SRC_DIR)/symtable.o: $(SRC_DIR)/symtable.c $(SRC_DIR)/symtable.h $(SRC_DIR)/ast.h $(SRC_DIR)/bst.h $(SRC_DIR)/error.h $(SRC_DIR)/var_type.h
	$(CC) $(CFLAGS) -c $(SRC_DIR)/symtable.c -o $(SRC_DIR)/symtable.o

$(SRC_DIR)/semantic.o: $(SRC_DIR)/semantic.c $(SRC_DIR)/semantic.h $(SRC_DIR)/ast.h $(SRC_DIR)/error.h $(SRC_DIR)/symtable.h $(SRC_DIR)/bst.h $(SRC_DIR)/var_type.h
	$(CC) $(CFLAGS) -c $(SRC_DIR)/semantic.c -o $(SRC_DIR)/semantic.o

$(SRC_DIR)/codegen.o: $(SRC_DIR)/codegen.c $(SRC_DIR)/codegen.h $(SRC_DIR)/ast.h $(SRC_DIR)/bst.h $(SRC_DIR)/error.h $(SRC_DIR)/symtable.h $(SRC_DIR)/var_type.h
	$(CC) $(CFLAGS) -c $(SRC_DIR)/codegen.c -o $(SRC_DIR)/codegen.o

clean:
	rm -f $(TARGET) $(OBJS)
