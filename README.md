# mcc

A small, self-hosting compiler for a subset of C. It reads one C file and writes
[flat assembler](https://flatassembler.net/) (FASM) source for a standalone Linux x86-64
executable. There is no libc and no linker: the runtime is written in the same C subset and
compiled in front of every program. (This is the `fasm-backend` branch; the `main` branch writes
the executable directly instead.)

| File | Purpose |
|------|---------|
| `mcc.c` | the runtime (`printf`, `malloc`, syscalls, ...) followed by the compiler: lexer, parser (emits IR), FASM back end |
| `mcc.h` | declarations: tokens, types, the IR, compiler state, prototypes, libc prototypes for gcc |
| `test.c` | unit tests, written in the mcc subset and compiled by mcc itself |
| `Makefile` | bootstrap, self-hosting check and tests |
| `LICENSE` | MIT license |

## Requirements

Linux x86-64, `gcc`, `fasm` and `make` (gcc is only needed for the first bootstrap build).

## Build

```
make          # builds ./mcc
make check    # mcc compiles itself again; the two assembly files must be identical
make test     # self-hosting check, unit tests, dead-code removal and error-message tests
make clean
```

Bootstrap stages:

1. `mcc0`: `mcc.c` built by gcc (uses libc).
2. `mcc1`: `mcc0 mcc.c > mcc1.asm`, assembled by fasm. This is a libc-free executable.
3. `mcc2.asm`: `mcc1 mcc.c > mcc2.asm`. `make check` compares it with `mcc1.asm`.

`mcc` is a copy of `mcc1`.

## Testing

`make test` runs:

1. the self-hosting check (`mcc1.asm` and `mcc2.asm` must be identical);
2. the unit tests in `test.c` (about 330 checks: literals, operators, constant folding,
   comparisons, `&&`/`||`, assignment, types, pointers, arrays, control flow, scopes, functions
   and globals). The test program is built by `mcc` itself. It also compiles and passes with gcc
   (`gcc -w -o t test.c`), which is how the expected values were validated;
3. a check that a trivial program assembles to under 1000 bytes, i.e. that unused runtime
   functions are dropped;
4. error reporting: bad programs must fail with exit status 1 and the right message.

When adding a test, run it under gcc first so the expected value is confirmed independently.

## Usage

```
./mcc prog.c > prog.asm
fasm prog.asm prog
chmod +x prog        # fasm does not set the executable bit
./prog
```

The output is ordinary FASM source. Temporaries live in stack slots (`[rbp-16]`) unless they are
block-local and held in `r10`/`r11`, `register` locals may be promoted to registers, and jump
labels are `L12`, C functions and globals get a `_` prefix. Every function is wrapped in
`if used _name ... end if`, so FASM leaves out functions that nothing calls, including most of the
runtime.

`mcc` finds its runtime by reading `mcc.c` from the directory of its own executable, so keep
`mcc.c` next to the `mcc` binary (or run it from that directory).

Errors are reported as `mcc: line N: message` on stderr, with exit status 1. Calls to functions
that are declared but never defined are reported by fasm (`undefined symbol`).

## The C subset

- **Types:** `int` (8 bytes, the same as `long`), `char` (1, signed), `long` (8), `void`, pointers of any depth,
  one-dimensional arrays (globals and locals).
- **Declarations:** global and local variables (locals may have expression initialisers; globals may have
  an integer-literal initialiser, optionally negated; several declarators per line), `enum { A, B = 5 }` constants, functions with up to 6 parameters,
  prototypes, `...` in prototypes.
- **Statements:** `if`/`else`, `while`, `do`/`while`, `for` (including `for (int i = 0; ...)`), `break`,
  `continue`, `return`, blocks.
- **Expressions:** `+ - * / %`, `& | ^ ~ << >>`, `== != < > <= >=`, `&& ||` (short circuit),
  `!`, unary `-`, `?:`, `=`, compound assignment (`+= -= *= /= %= &= |= ^= <<= >>=`), prefix/postfix `++`/`--`, `* &`, `[]`, calls, casts,
  `sizeof(type)`, integer/char/string literals (`\n \t \r \0` and escaped characters).
- **Preprocessor:** `#include "file"` is followed; `#define NAME <integer>` (optionally negative) defines a constant usable wherever an enum constant is; every other `#` line is ignored.

Not supported: `struct`, `union`, `switch`, `goto`, `typedef`, `unsigned`, `float`/`double`,
function pointers, initialised globals with non-literal values, array initialisers, `sizeof(expr)`, the comma operator,
string concatenation, function-like or non-integer `#define`, `/* */` comments
(use `//`), empty `for` clauses (`for (;;)`; write `while (1)`), and `(void)` parameter lists
(write `()`).

Other behaviour to know about:

- Single pass, no type checking. Pointer arithmetic is scaled; everything else is 64-bit, so `int`
  arithmetic does not wrap at 32 bits.
- Functions must be declared (a prototype or a definition) before they are called; calling an
  undeclared function is an error. Declaring a function and never defining it is only reported by
  fasm when something calls it.
- Limits: 2000 symbols and 131072 bytes of symbol names, 4095 characters per string literal.
  There is no limit on code size or globals beyond what fasm itself accepts.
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
               | "do" stmt "while" "(" expr ")" ";"
               | "for" "(" ( local-decl | expr ";" ) expr ";" expr ")" stmt
               | "return" [ expr ] ";"
               | "break" ";"
               | "continue" ";"
               | expr ";"

local-decl   ::= base-type local-var { "," local-var } ";"
local-var    ::= { "*" } ID [ "[" NUM "]" ] [ "=" assign ]            no initializer for arrays

expr         ::= assign
assign       ::= binary [ "?" assign ":" assign
                        | ( "=" | "+=" | "-=" | "*=" | "/=" | "%=" | "&=" | "|=" | "^=" | "<<=" | ">>=" ) assign ]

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

The keywords are `if else while do for return break continue int char long void enum sizeof`.
Operators and punctuation: `+ - * / % & | ^ ~ ! < > = ? : , ; ( ) [ ] { }`, `== != <= >= && ||`,
`<< >> ++ -- += -= *= /= %= &= |= ^= <<= >>=` and `...`.

What the grammar does not say (these are checked later and reported as errors): the left side of an
assignment, `++`, `--` and `&` must be an lvalue; `*` and `[]` need a pointer; calls need a
declared function and at most 6 arguments; functions have at most 6 parameters; `break` and
`continue` need an enclosing loop.

## Runtime

The runtime is the region at the top of `mcc.c` between `#ifdef __MCC__` and `#endrt`. gcc skips
it; mcc compiles it in front of every program (and skips it when the program is `mcc.c` itself).

Provided: `read`, `write`, `open`, `close`, `lseek`, `exit`, `malloc`, `strlen`, `strcmp`,
`strncmp`, `strcpy`, `printf`, `dprintf`.

- `malloc` is a bump allocator on `brk`; nothing is ever freed.
- `printf` takes at most 5 arguments after the format and `dprintf` at most 4 (there are no
  `va_list`s: the arguments arrive in registers). Supported formats: `%d`, `%ld`, `%s`, `%c`, `%%`.
- Output to fd 1 is buffered and flushed by `exit` (and when `main` returns). A crashing program
  loses its buffered output.
- Runtime names (`putCh`, `outBuf`, ...) are visible to your program, so don't reuse them.

## How it works

- **Two stages, no AST.** The parser builds three-address IR for each function as it reads it
  (operations are listed in `mcc.h`, with values held in numbered virtual registers). A separate
  back end then prints FASM for the whole program. The parser never prints assembly, so the IR is the
  place to add optimisations or another target.
- **Lvalues.** An expression that names a variable yields the address of the variable, and a load
  is emitted only when its value is needed. `&&` and `||` short-circuit with branches on the IR.
- **Types** are small integers: base type 1..4 (`char`, `int`, `long`, `void`) plus 8 per level of
  pointer.
- **Binary operators** use precedence climbing. Each operand becomes a virtual register, and one IR
  operation combines them.
- **Optimizer.** Before the back end runs, each function's IR is rewritten in place. Constants are
  folded, branches on constants are resolved, unreachable code is dropped, and pure operations whose
  results are never read are removed. A vreg counts as a constant only if exactly one op writes it, so
  the results of `&&`, `||` and `?:` (written on several paths) are never folded. Division and modulus
  are not folded or removed when they could trap.
- **Inlining.** A call to an already-defined function of at most 40 IR ops (and without string data) is
  replaced by a copy of its IR. The copy's vregs, labels and locals are renumbered into the caller, the
  arguments are stored into the copied parameter slots, and each `return` jumps to the end of the copy.
  Recursive calls are not inlined, since the callee is not complete when they are parsed.
- **Local promotion.** Up to five scalar locals declared `register` are moved into the callee-saved
  registers `rbx`, `r12`-`r15`. Other locals, arrays, and locals whose address escapes stay in
  memory. Promoted locals are saved and restored in the prologue and epilogue.
- **Block-local temporaries.** A temporary written once and read later in the same basic block, with
  no call in between, lives in the scratch register `r10` or `r11` instead of a stack slot. Others
  keep their slot.
- **Compare and branch.** A comparison whose result is read only by the branch right after it is emitted as
  `cmp` followed by a `jcc`, with no `setcc` and no bool in a register.
- **Post-decrement tests.** `while (i--)` tests the copy of `i` taken before the decrement. That test is
  rewritten to compare the decremented value with the decrement's amount, so the loop tests `i` directly
  and needs no separate copy.
- **Read-modify-write.** A load, a constant `+`/`-`, and a store to the same unpromoted local or global
  (`x++`, `x += k`) become one `add` to memory. The value must have no other reader, so a
  postfix or assignment value that is used is left alone, and a byte slot wraps modulo 256.
- **Branch over jump.** A conditional branch that skips a jump (`bz L1; jmp L2; L1:`) is inverted to a
  single branch to `L2`. A loop's back edge is then one `jcc`.
- **Forwarding into promoted locals.** After `d = s` where `d` is a promoted local, later reads of `s` in
  the same block read `d` until either is written. Copies into promoted locals are not propagated
  backwards. Register-to-register `+`/`-` of a constant is emitted as `lea`, and a branch on a register
  is emitted as `test reg,reg`. Multiplication by a constant uses `shl` for powers of two and
  `imul rax,rax,imm32` for other 32-bit constants; shifts by a constant 0–63 use `shl`/`sar` with an
  immediate count.
- **Jump and temporary elision.** A `jmp` to the label that immediately follows is dropped. A temporary
  whose next reader (skipping folded constants, which emit nothing) reads it once, and loads it into `rax`
  first, is not reloaded: `rax` still holds the value. This covers constants, copies, arithmetic, loads,
  and the address of a local, global, or string. If it has no other reader, it is not stored to its
  stack slot either.
- **Back end.** Other temporaries still live in stack slots, and every operation loads its operands into
  registers, computes, and stores the result back. A load or store of a local that stays in memory
  addresses it directly (`[rbp-8]`), so the address is not computed. Constants that fit in 32 bits are emitted as
  immediates, and `inc`/`dec` are used for `±1`. Sub-word locals are sign-extended when loaded.
- **Calls** follow the System V convention (up to 6 register arguments). `rsp` is aligned to 16
  around each call by saving it on the re-aligned stack.
- **Symbols** (keywords, enum constants, globals, functions, then locals) share one table, which is
  popped back at the end of each scope.
- **Output.** A function is wrapped in `if used _name`, which makes FASM drop it when nothing refers
  to it (this is resolved over several assembler passes, so a chain of unused functions disappears
  entirely). String literals and globals are placed at the end with `postpone`, and jumps use
  FASM's automatic short/near selection.
- **Executable layout.** One ELF segment is produced by FASM (`format ELF64 executable`); globals
  go in a separate zero-filled writable segment that takes no file space. The entry point is a
  small stub that calls `main(argc, argv)` and passes the result to `exit`.
