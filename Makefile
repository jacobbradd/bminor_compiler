HEADERS := $(shell find ./src -maxdepth 2 -name "*.h" ! -path "*/.*")
SOURCES := $(shell find ./src -maxdepth 2 -name "*.c" ! -path "*/.*")
OBJECTS = $(SOURCES:.c=.o)
DIRS := $(shell find . -type d ! -path "*/.*")

LEXERDEPS = ./src/lexer/tokens.o ./src/lexer/b_minor_lexer.o ./src/lexer/b_minor_flex.o

TARGET = b_minor

CRITERION_CFLAGS = $(shell pkg-config --cflags criterion)
CRITERION_LIBS = $(shell pkg-config --libs criterion)
ASAN = -fsanitize=address
CC = gcc
CFLAGS = -g $(ASAN) -fdiagnostics-color=always -Wall -std=gnu23 $(addprefix -I,$(DIRS))

.PHONY = all clean

all: b_minor

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $(OBJECTS)

test: test_lex

test_lex: $(LEXERDEPS) ./test/test_lex.c
	$(CC) $(CFLAGS) $(CRITERION_(CFLAGS) -o ./test/test_lex $^ $(CRITERION_LIBS)

/%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@


clean:
	rm -f $(OBJECTS) $(TARGET) ./test/test_lex
