HEADERS := $(shell find ./src -maxdepth 2 -name "*.h" ! -path "*/.*")
SOURCES := $(shell find ./src -maxdepth 2 -name "*.c" ! -path "*/.*")
OBJECTS = $(SOURCES:.c=.o)
DIRS := $(shell find . -type d ! -path "*/.*")


LEXERDEPS = ./src/lexer/tokens.o ./src/lexer/b_minor_lexer.o ./src/lexer/b_minor_flex.o
HASHDEPS = ./src/data_types/hash_fn.o
ARENADEPS = ./src/data_types/arena.o
DBGUDEPS = ./src/debug_utilities/parser_fail_print.o
VTYPEDEPS = $(ARENADEPS) $(HASHDEPS) ./src/vtype/vtype.o ./src/vtype/type_registry.o
TSDEPS = $(ARENADEPS) $(DBGUDEPS) ./src/lexer/tokens.o ./src/parser/token_stream.o
ASTDEPS = $(VTYPEDEPS) $(ARENADEPS) ./src/ast/ast.o ./src/ast/ast_decls.o ./src/ast/ast_stmts.o
SYMDEPS = $(ARENADEPS) ./src/symbol/symbol.o ./src/symbol/sym_registry.o
PARSERDEPS = $(TSDEPS) $(ASTDEPS) ./src/parser/parser.o ./src/parser/expr_parser.o ./src/parser/type_parser.o
TARGET = b_minor

CRITERION_CFLAGS = $(shell pkg-config --cflags criterion)
CRITERION_LIBS = $(shell pkg-config --libs criterion)
ASAN = -fsanitize=address
CC = gcc
CFLAGS = -g $(ASAN) -fdiagnostics-color=always -Wall -std=gnu2x $(addprefix -I,$(DIRS))

.PHONY = all clean

all: b_minor

vtype: ./src/vtype/vtype.o ./src/vtype/type_registry.o
parser: $(PARSERDEPS)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $(OBJECTS)

test: test_lex test_token_stream test_ast test_arena test_vtype

test_lex: $(LEXERDEPS) ./test/test_lex.c
	$(CC) $(CFLAGS) $(CRITERION_CFLAGS) -o ./test/test_lex $^ $(CRITERION_LIBS)

test_token_stream: $(TSDEPS) ./test/test_token_stream.c
	$(CC) $(CFLAGS) $(CRITERION_CFLAGS) -o ./test/test_token_stream $^ $(CRITERION_LIBS)

test_ast: $(ASTDEPS) ./test/test_ast.c
	$(CC) $(CFLAGS) $(CRITERION_CFLAGS) -o ./test/test_ast $^ $(CRITERION_LIBS)

test_arena: ./test/test_arena.c
	$(CC) $(CFLAGS) $(CRITERION_CFLAGS) -o ./test/$@ $^ $(CRITERION_LIBS)

test_vtype: $(HASHDEPS) $(ARENADEPS) ./test/test_vtype.c
	$(CC) $(CFLAGS) $(CRITERION_CFLAGS) -o ./test/$@ $^ $(CRITERION_LIBS)

test_symbol: $(ARENADEPS) ./test/test_symbol.c
	$(CC) $(CFLAGS) $(CRITERION_CFLAGS) -o ./test/$@ $^ $(CRITERION_LIBS)






/%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@


clean:
	rm -f $(OBJECTS) $(TARGET) ./test/test_lex ./test/test_token_stream ./test/test_ast ./test/test_vtype ./test/test_arena ./test/test_symbol
