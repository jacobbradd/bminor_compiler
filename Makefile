HEADERS := $(shell find ./src -maxdepth 2 -name "*.h" ! -path "*/.*")
SOURCES := $(shell find ./src -maxdepth 2 -name "*.c" ! -path "*/.*")
OBJECTS = $(SOURCES:.c=.o)
DIRS := $(shell find . -type d ! -path "*/.*")

LEXERDEPS = ./src/lexer/tokens.o ./src/lexer/b_minor_lexer.o ./src/lexer/b_minor_flex.o
ARENADEPS = ./src/data_types/arena.o
PARSERINTDEPS = ./src/parser/parser_fail_print.o
TSDEPS = $(ARENADEPS) $(PARSERINTDEPS) ./src/lexer/tokens.o ./src/parser/token_stream.o
ASTDEPS = $(ARENADEPS) ./src/ast/ast.o ./src/ast/ast_decls.o ./src/ast/ast_stmts.o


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

test: test_lex test_token_stream test_ast

test_lex: $(LEXERDEPS) ./test/test_lex.c
	$(CC) $(CFLAGS) $(CRITERION_(CFLAGS) -o ./test/test_lex $^ $(CRITERION_LIBS)

test_token_stream: $(TSDEPS) ./test/test_token_stream.c
	$(CC) $(CFLAGS) $(CRITERION_(CFLAGS) -o ./test/test_token_stream $^ $(CRITERION_LIBS)

test_ast: $(ASTDEPS) ./test/test_ast.c
	$(CC) $(CFLAGS) $(CRITERION_(CFLAGS) -o ./test/test_ast $^ $(CRITERION_LIBS)




/%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@


clean:
	rm -f $(OBJECTS) $(TARGET) ./test/test_lex ./test/test_token_stream
