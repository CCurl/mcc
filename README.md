# mcc

A small, self-hosting compiler for a subset of C. It reads one C file and writes a standalone
Linux x86-64 ELF executable directly: no assembler, no linker, no libc. The runtime is written in
the same C subset and compiled in front of every program.

| File | Purpose |
|------|---------|
| `mcc.c` | the runtime (`printf`, `malloc`, syscalls, ...) followed by the compiler |
| `mcc.h` | declarations: tokens, types, compiler state, prototypes, libc prototypes for gcc |
| `test.c` | unit tests, written in the mcc subset and compiled by mcc itself |
| `Makefile` | bootstrap, self-hosting check and tests |
| `LICENSE` | MIT license |

## Requirements

Linux x86-64, `gcc` and `make` (gcc is only needed for the first bootstrap build).

## Build

```
make          # builds ./mcc
make check    # mcc compiles itself again; the two executables must be identical
make test     # self-hosting check, unit tests, -S consistency and error-message tests
make clean
```

Bootstrap stages:

1. `mcc0`: `mcc.c` built by gcc (uses libc).
2. `mcc1`: `mcc0 -o mcc1 mcc.c`. This is a libc-free executable.
3. `mcc2`: `mcc1 -o mcc2 mcc.c`. `make check` compares it byte for byte with `mcc1`.

`mcc` is a copy of `mcc1`.

## Testing

`make test` runs:

1. the self-hosting check (`mcc1` and `mcc2` must be identical);
2. the unit tests in `test.c` (about 330 checks: literals, operators, constant folding,
   comparisons, `&&`/`||`, assignment, types, pointers, arrays, control flow, scopes, functions
   and globals). The test program is built by `mcc` itself. It also compiles and passes with gcc
   (`gcc -w -o t test.c`), which is how the expected values were validated;
3. a check that `-S` does not change the generated executable;
4. error reporting: bad programs must fail with exit status 1 and the right message.

When adding a test, run it under gcc first so the expected value is confirmed independently.

## Usage

```
./mcc [-S] [-o output] file.c
./mcc -o prog prog.c && ./prog
./mcc -S -o prog prog.c > prog.lst
```

The output defaults to `a.out` and is created with mode 0755.

`-S` also prints an assembly listing of your program (not the runtime) to stdout, in Intel syntax,
with function names, jump labels, string literals as comments and a list of globals. The listing
is produced by the same code that emits the machine code, so it shows exactly what was generated;
the executable is identical with or without `-S`. Frame sizes appear as `sub rsp,F12` with the
value given by a matching `F12 = 32` line after the function.

`mcc` finds its runtime by reading `mcc.c` from the directory of its own executable, so keep
`mcc.c` next to the `mcc` binary (or run it from that directory).

Errors are reported as `mcc: line N: message` on stderr, with exit status 1.

## The C subset

- **Types:** `int` (4 bytes), `char` (1, signed), `long` (8), `void`, pointers of any depth,
  one-dimensional arrays (globals and locals).
- **Declarations:** global and local variables (locals may have initialisers, and several
  declarators per line), `enum { A, B = 5 }` constants, functions with up to 6 parameters,
  prototypes, `...` in prototypes.
- **Statements:** `if`/`else`, `while`, `for` (including `for (int i = 0; ...)`), `break`,
  `continue`, `return`, blocks.
- **Expressions:** `+ - * / %`, `& | ^ ~ << >>`, `== != < > <= >=`, `&& ||` (short circuit),
  `!`, unary `-`, `?:`, `=`, `+=`, `-=`, prefix/postfix `++`/`--`, `* &`, `[]`, calls, casts,
  `sizeof(type)`, integer/char/string literals (`\n \t \r \0` and escaped characters).
- **Preprocessor:** `#include "file"` is followed; every other `#` line is ignored.

Not supported: `struct`, `union`, `switch`, `do`, `goto`, `typedef`, `unsigned`, `float`/`double`,
function pointers, initialised globals, array initialisers, `sizeof(expr)`, the comma operator,
compound assignment other than `+=` and `-=`, string concatenation, `#define`, `/* */` comments
(use `//`), empty `for` clauses (`for (;;)`; write `while (1)`), and `(void)` parameter lists
(write `()`).

Other behaviour to know about:

- Single pass, no type checking. Pointer arithmetic is scaled; everything else is 64-bit, so `int`
  arithmetic does not wrap at 32 bits.
- Functions must be declared (a prototype or a definition) before they are called; calling an
  undeclared function is an error, as is declaring one that is never defined.
- Limits: 1 MB of code, 256 KB of string literals, 2000 symbols, 100000 labels and as many
  jumps/calls. Globals can be any size (they are not stored in the executable).
- Locals are never reused between scopes, and the frame is sized for all of them.

## Grammar

The syntax `mcc` accepts, in EBNF, written from the parser. Notation: `"x"` is a literal token,
`{ x }` means zero or more, `[ x ]` means optional, `( a | b )` groups, and `|` separates
alternatives. `ID`, `NUM`, `CHAR` and `STRING` are tokens described below the grammar.

```
program      ::= { top-decl }

top-decl     ::= enum-decl
               | type ID "(" [ params ] ")" ( ";" | block )          function or prototype
               | base-type var-decl { "," var-decl } ";"             global variables

enum-decl    ::= "enum" "{" [ enumerator { "," enumerator } [ "," ] ] "}" ";"
enumerator   ::= ID [ "=" NUM ]

params       ::= param { "," param } [ "," "..." ]  |  "..."
param        ::= base-type { "*" } [ ID ] [ "[" "]" ]

type         ::= base-type { "*" }
base-type    ::= "char" | "int" | "long" | "void"
var-decl     ::= { "*" } ID [ "[" NUM "]" ]

block        ::= "{" { stmt } "}"

stmt         ::= block
               | local-decl
               | ";"
               | "if" "(" expr ")" stmt [ "else" stmt ]
               | "while" "(" expr ")" stmt
               | "for" "(" ( local-decl | expr ";" ) expr ";" expr ")" stmt
               | "return" [ expr ] ";"
               | "break" ";"
               | "continue" ";"
               | expr ";"

local-decl   ::= base-type local-var { "," local-var } ";"
local-var    ::= { "*" } ID [ "[" NUM "]" ] [ "=" assign ]            no initializer for arrays

expr         ::= assign
assign       ::= binary [ "?" assign ":" assign
                        | ( "=" | "+=" | "-=" ) assign ]

binary       ::= or
or           ::= and   { "||" and }
and          ::= bitor { "&&" bitor }
bitor        ::= bitxor { "|" bitxor }
bitxor       ::= bitand { "^" bitand }
bitand       ::= equality { "&" equality }
equality     ::= relation { ( "==" | "!=" ) relation }
relation     ::= shift { ( "<" | ">" | "<=" | ">=" ) shift }
shift        ::= additive { ( "<<" | ">>" ) additive }
additive     ::= term { ( "+" | "-" ) term }
term         ::= unary { ( "*" | "/" | "%" ) unary }

unary        ::= ( "-" | "!" | "~" | "*" | "&" | "++" | "--" ) unary
               | "(" type ")" unary                                   cast
               | "(" expr ")" postfix
               | primary postfix
postfix      ::= { "[" expr "]" | "++" | "--" }

primary      ::= NUM | CHAR | STRING
               | "sizeof" "(" type ")"
               | ID                                                   variable or enum constant
               | ID "(" [ assign { "," assign } ] ")"                 call
```

Tokens:

```
ID       ::= ( letter | "_" ) { letter | digit | "_" }                at most 63 characters
NUM      ::= digit { digit }  |  "0x" hex-digit { hex-digit }
CHAR     ::= "'" ( any character | "\" any character ) "'"           \n \t \r \0 have their usual
                                                                      meaning, "\c" is c otherwise
STRING   ::= '"' { any character | "\" any character } '"'            at most 4095 characters
comment  ::= "//" up to the end of the line
directive::= "#include" '"' file '"'  |  "#" anything else, which is ignored
```

The keywords are `if else while for return break continue int char long void enum sizeof`.
Operators and punctuation: `+ - * / % & | ^ ~ ! < > = ? : , ; ( ) [ ] { }`, `== != <= >= && ||`,
`<< >> ++ -- += -=` and `...`.

What the grammar does not say (these are checked later and reported as errors): the left side of an
assignment, `++`, `--` and `&` must be an lvalue; `*` and `[]` need a pointer; calls need a
declared function and at most 6 arguments; functions have at most 6 parameters; `break` and
`continue` need an enclosing loop; and every declared function must be defined.

## Runtime

The runtime is the region at the top of `mcc.c` between `#ifdef __MCC__` and `#endrt`. gcc skips
it; mcc compiles it in front of every program (and skips it when the program is `mcc.c` itself).

Provided: `read`, `write`, `open`, `close`, `lseek`, `exit`, `malloc`, `strlen`, `strcmp`,
`strncmp`, `strcpy`, `printf`, `dprintf`, `sprintf`.

- `malloc` is a bump allocator on `brk`; nothing is ever freed.
- `printf` takes at most 5 arguments after the format, `dprintf` and `sprintf` at most 4 (there are
  no `va_list`s: the arguments arrive in registers). Supported formats: `%d`, `%ld`, `%x`, `%s`,
  `%c`, `%%`.
- Output to fd 1 is buffered and flushed by `exit` (and when `main` returns). A crashing program
  loses its buffered output.
- Runtime names (`putCh`, `outBuf`, ...) are visible to your program, so don't reuse them.

## How it works

- **Single pass, no AST.** The parser emits code as it goes. Each expression is described by an
  "operand state" (`vk`) that says where its value is, and code is only emitted once the value is
  needed (`rv()` puts it in `rax`). The states are: in `rax`; an lvalue whose address is in `rax`;
  a local variable; a global variable; a constant; or "in the flags" after a comparison.
- **Cheap simple operands.** Because variables, constants and comparisons stay pending, `x + 5`
  becomes `mov rax,[x]; add rax,5` with no push/pop, constant expressions fold at compile time,
  `if (a < b)` becomes `cmp; jge`, and `a[i]` becomes one `lea` with a scaled index. `&&` and `||`
  still go through the generic path.
- **Types** are small integers: base type 1..4 (`char`, `int`, `long`, `void`) plus 8 per level of
  pointer.
- **Binary operators** use precedence climbing. If the right operand is not simple, the left
  operand is pushed, the right one evaluated, and the two popped and combined.
- **Calls** follow the System V convention (up to 6 register arguments). `rsp` is aligned to 16
  around each call by saving it on the re-aligned stack.
- **Symbols** (keywords, enum constants, globals, functions, then locals) share one table, which is
  popped back at the end of each scope.
- **Machine code.** The compiler contains a tiny x86-64 encoder (`b1`..`b4`, `movRR`, `movImm`,
  ...) of about 35 instruction forms. Jumps and calls always use 32-bit displacements, recorded as
  fixups and patched at the end, so there is no jump-size optimisation. The frame size in each
  function's prologue is patched once the body has been compiled.
- **Listing.** Every instruction is emitted through a helper that also formats it as text when
  `-S` is given. Listing lines are held back by one so that a `push` that turns out to be
  unnecessary (the right operand was simple) can be dropped before it is printed.
- **Executable layout.** One ELF header with three `PT_LOAD` segments: code at `0x400000` (r-x),
  string literals at `0x500000` (r--, page-aligned in the file), and globals at `0x600000` (rw-,
  zero-filled and not stored in the file). Because the data addresses are fixed, they are known
  while compiling and need no fixups. The entry point is a small stub that calls `main(argc, argv)`
  and passes the result to `exit`.
