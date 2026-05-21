CC = gcc
CFLAGS = -Wall -Wextra -std=c99
SRCS = src/main.c src/lexer/lexer.c src/parser/parser.c src/codegen/codegen.c
TARGET = gojo.exe

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CC) $(SRCS) -o $(TARGET) $(CFLAGS)

clean:
	del /Q $(TARGET) 2>nul || rm -f $(TARGET)
