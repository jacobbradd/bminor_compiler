# Parser
This describes the parser which has been split into four files:
- `ast.c` consists of constructors and copy logic for the Abstract Syntax Tree (AST).
- `token_stream.c` reads and stores tokens from a lexed file.
- `parser.c` initialises the token stream and parses down to expressions.
- `expr_parser.c` contains the logic for parsing expressions via Pratt parsing.

A "program" is just a sequential list of declarations, for example, a list of variables and functions. A declaration has the form
```
<id> : <type> (= [definition])? ;
```
A "definition" is either an expression, or a code block for functions.

The actual "code" logic is written in the definition of the functions, which themselves are defined via a sequential list of statements. The basic hierarchy is 
```
declaration -> statements -> expressions
```
where expressions include basic operations and function calls. Note however that declarations can include expressions and statements can include declarations.

## Grammar
The non-expression part the grammar is parsed with a simple top-down parser with one lookahead token (LL(1)), while expressions are not parsed in a conventional LR grammar and are better expressed with operator precedence (Pratt parsing).

To express the grammar formally was done on paper, but a bit too verbose to be written here. Instead, here is an outline:
```
<program> := <empty> | <decl> <program>
<decl> :=  <decl_fn> | <decl_nonfn>
<decl_nonfn> := <id> \: <type> (\= <expr>)? \;
<decl_fn> := <id> \: function <type> (\=? <code>)? \;
<code> := \{ \} | \{ <stmts> \}
<stmts> := <stmt> | <stmt><stmts>  
<stmt> := <print_stmt> | ... | <code> | <expr>
(example) <ifelse_stmt> = if\(<expr>\) <stmt> (else <stmt>)?
```

`<type>`, for example, has its own LL(1) definition (due to function and array declaration) and will be described informally.
`<expr>` is effectively self-contained and can be described by operator precedence. Roughly, the order of operations are
```
prefix: ++ -- ! ~ -
infix left-assocative: * / % + - < <= > >= == != & ^ | && || 
infix right-associative: =
postfix: ++ --
```
Special (infix) "operators" include `(`, acts as `<id> \( (<expr>,)* \)`, and `[`, which acts as `<id>\[<expr>\]`.
Special prefix operators include `(` as `\(<expr>\)` (for explicit precedence) and `{` as `\{ (<expr>,)* \}` (for arrays).

`TODO: there is a bug with prefix operators, to be fixed in unit testing.`

## AST 

The output of the parser is an abstract syntax tree (AST). Such a structure makes a lot of sense for expressions, and makes a bit less sense for the rest.

As declarations are sequential, they are structured in a linked list structure. As data they hold their type and definition data (e.g. an integer if they are of type int). If they are a function, they hold a pointer to a code block, which itself is a linked list of statements.

Statements (arranged in code blocks) can consist of many things. Currently supported statements:
-  print statements
*  if/else statements
*  for statements
*  code blocks (using braces; variables are scoped)
*  expressions
*  local declarations
*  return statements

Code blocks are again a linked list of statements, but in their data they can point to multiple other statements (e.g. in an if/else statement). In total a statement can point to up to three expressions (in a `for` loop) and up to two statements.

Expressions hold the core of the AST and have a simple binary tree structure. They hold their type (e.g. `int`, `string`, filled in during semantic analysis), their expression kind (e.g. an operator or literal), pointers to their children and any literal data they may hold (either an identifier string, a literal string or a literal integer).

`TODO: probably move the type data out of the AST and into its own structure`

## Input
The input to the parser is a file consisting of tokens. The parser reads tokens in a stream, possibly looking ahead one token. This is encapsulated in `token_stream.c`, which is initialised with `token_stream_init(file)`.
## Arena
I recently decided to store data in an arena structure. This means that, before the parser can be used, an arena must be set up to hold the AST with `ast_setup(arena)`.

