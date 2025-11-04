# MiniSQLite

MiniSQLite is a deliberately tiny, self-contained reimplementation of a sliver of SQLite's architecture. It is meant for educational exploration rather than production use. The project mirrors three of SQLite's major subsystems at a high level—parsing, a virtual machine/execution layer, and an in-memory database/pager—while keeping the codebase under a few hundred lines.

## Goals

* Showcase how SQL text is tokenized and turned into a tree of statements.
* Demonstrate how an execution engine can evaluate those statements against a database.
* Keep all state in memory so the focus stays on control flow instead of I/O.
* Provide a REPL similar to the SQLite shell for interactive experiments.

## Supported SQL

Only a minimal subset of SQL is recognized:

* `CREATE TABLE <name> (<column> <type>, ...)`
* `INSERT INTO <name> VALUES (<literal>, ...)`
* `SELECT * FROM <name>`

Column types are parsed and stored but are not enforced; every value is treated as a string literal. Identifiers and literals must be unquoted tokens without spaces.

## File Layout

```
contrib/minisqlite/
├── README.md          – project overview and build instructions
├── Makefile           – standalone build rules (`make minisqlite`)
├── minisqlite.c       – REPL and program entry point
├── ms_database.c/.h   – in-memory database objects and helpers
├── ms_parser.c/.h     – very small SQL tokenizer and parser
└── ms_vm.c/.h         – execution engine that interprets parsed statements
```

The naming echoes SQLite's `pager`, `btree`, and `vdbe` subsystems, but MiniSQLite intentionally leaves out features like transactions, disk persistence, indices, and expression evaluation.

## Building and Running

From the repository root:

```sh
cd contrib/minisqlite
make
./minisqlite
```

The shell prints the AST that results from parsing each statement. This makes it easier to correlate SQL input with the execution steps performed by the virtual machine.

## Example Session

```
MiniSQLite> CREATE TABLE users (id INT, name TEXT);
[parser] statement: CREATE TABLE users (id INT, name TEXT)
[exec] created table 'users' with 2 columns
MiniSQLite> INSERT INTO users VALUES (1, Alice);
[parser] statement: INSERT INTO users VALUES (1, Alice)
[exec] inserted row into 'users'
MiniSQLite> SELECT * FROM users;
[parser] statement: SELECT * FROM users
[exec] table 'users'
  id = 1
  name = Alice
MiniSQLite> .exit
```

Use `.exit` or EOF (Ctrl-D) to leave the shell.

## Extending the Prototype

The code is intentionally written with lots of comments and with clearly separated steps so you can extend it. Possible experiments include:

* Support quoted identifiers and string literals.
* Add expression evaluation so `SELECT name FROM users` works.
* Persist the database by serializing tables to disk on exit and reloading them on startup.
* Introduce rudimentary transaction handling by staging changes before applying them.

## License

MiniSQLite inherits the SQLite project license and is released into the public domain.
