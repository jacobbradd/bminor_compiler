# Registries

There are currently two "registries", which are arrays consisting of interned objects.
The two registries are for types and symbols respectively.

## Type registry

This is currently set up as a `map<type_id, vtype>` (just an array: `type_id` is sequential), not a singleton.
A "singleton" interface is set up with `vtype`, which is initialised with `vtype_init()`.
This is definitely subject to change.

A `vtype` consists of a primitive type (`int`, `array`, etc.) and possible additional data
for arrays and functions, including a list of argument types and return type for functions.

`vtype` objects can be made with `create_vtype_[kind]` which will automatically intern it and return an id.
To retrieve the underlying `vtype`, use `get_type(id)`.

As typical for interns, `vtype`s are checked to be unique with an internal `map<vtype, type_id>`.
Calling `create` when the vtype already exists just returns the corresponding id.

## Symbol registry

This is similarly set up as `map<sym_id, symbol>`.
It is already a singleton and must be initialised with `sym_registry_init()`.

A `symbol` consists of a name, a type, and locality (whether it is a global or local variable, or a function argument).
Symbols are gotten by `get_symbol(id)`.

To actually build the registry, a symbol table should be initialised, which is a `stack<map<symbol, sym_id>>`.
It is initialised by `sym_table_init()`, and the stack is pushed via `sym_table_enter()` and popped via `sym_table_exit()`.
There is a special `sym_table_enter_fn([return type])` to keep track of the return type of the current function scope.
`symbol`s are entered into the registry via `sym_table_insert[_kind](name, type, is_defined)`.
Definedness is only important for semantic analysis; it is kept track of by the symbol table.

You can otherwise use `register_symbol()` directly, though uniqueness is not checked.

Here, `symbol`s are checked for uniqueness within its scope (for declarations) during semantic analysis,
using `sym_table_has_in_top(name)`. For looking up a symbol reference, use `sym_map_lookup(name)` or `sym_map_lookup_fn(name)`.

### How to fill in the registry via the symbol table

After `sym_table` is initialised, enter the global scope with `sym_table_enter()`. Code block scopes are entered with this, while
function scopes are entered with `sym_table_enter_fn(return type)`. Exit scope with `sym_table_exit[_fn]()`.

To find a symbol in the table, use `sym_table_lookup[_fn](name)`, which also gives scope data and definedness data.
A shallower search to check duplicates can be done via `sym_table_has_in_top(name)`.

To insert into the table, use `sym_table_insert(name, type, is_defined)`, with `_fn` and `_arg` variants.