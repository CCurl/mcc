# mcc - a minimalistic self-hosting C compiler

A small, self-hosting compiler for a subset of C. It reads one C file and writes
[flat assembler](https://flatassembler.net/) (fasm) source to stdout, for a standalone
Linux x86-64 executable. There is no libc and no linker: the runtime is written in the
same C subset and included by every program.

| File | Purpose |
|------|---------|
| `mcc.c` | the parser / compiler |
| `mcc.h` | declarations: tokens, types, compiler state, prototypes, libc prototypes |
| `optimizer.c` | IR-to-IR optimizations, run on each function before `asm-gen.c` emits it |
| `asm-gen.c` | generates the assembly output from the IR. Change this file for other targets. |
| `runtime.c` | the runtime (`printf`, `malloc`, syscalls, ...), included by programs |
| `test.c` | unit tests, written in the mcc subset and compiled by mcc itself |
| `Makefile` | bootstrap, self-hosting check and tests |
| `LICENSE` | MIT license |

## Requirements

Linux x86-64, `gcc`, `fasm` and `make` (gcc is only needed for the first bootstrap build).

## Build

```
make          # builds ./mcc
make check    # mcc compiles itself again; the two assembly files must be identical
make test     # unit tests, dead-code removal and error-message tests
make clean
make build SRC=prog   # compiles prog.c to ./prog (SRC must be set; it is the file name without .c)
```

Bootstrap stages:

1. `mcc0`: `mcc.c` built by gcc (uses libc).
2. `mcc1`: `mcc0 mcc.c > mcc1.asm`, assembled by fasm. This is a libc-free executable.
3. `mcc2.asm`: `mcc1 mcc.c > mcc2.asm`. `make check` compares it with `mcc1.asm`.

`mcc` is a copy of `mcc1`.

## Testing

`make test` runs:

1. the unit tests in `test.c` (about 380 checks: literals, operators, constant expressions,
   comparisons, `&&`/`||`, assignment, types, pointers, arrays, control flow, scopes, functions,
   register parameters, globals, and the increment and compare-and-branch optimizations). The test 
   program is built by `mcc` itself. It also compiles and passes with gcc (`gcc -w -o t test.c`),
   which is how the expected values were validated;
2. a check that a trivial program assembles to under 1000 bytes, i.e. that unused runtime
   functions are dropped;
3. error reporting: bad programs must fail with exit status 1 and the right message.

The self-hosting check is separate: `make check` (`mcc1.asm` and `mcc2.asm` must be identical).

When adding a test, run it under gcc first so the expected value is confirmed independently.

## Usage

```shell
# prog.c starts with #include "runtime.c" (see Runtime below)
# NOTE: fasm does not set the executable bit
mcc prog.c > prog.asm && fasm prog.asm prog && chmod +x prog

# or

make build SRC=prog

./prog
```

The output is ordinary fasm source and worth reading. Locals are numeric offsets from
`rbp` (`[rbp-16]`), jump labels are `L12`, C functions and globals get a `_` prefix,
and frame sizes are equates (`L68 = 48`). Every function is wrapped in `if used _name ... end if`,
so fasm leaves out functions that are not called, including functions of the runtime.

`mcc` supports the standard optional `argc` and `argv` parameters for main.

Errors are reported as `mcc: line N: message` on stderr, with exit status 1.
Calls to functions that are declared but never defined are reported by fasm (`undefined symbol`).

## The C subset

- **Types:** `int` and `long` (8 bytes each), `char` (1, signed), `void`, pointers of any depth,
  one-dimensional arrays (globals and locals).
- **Declarations:** global and local variables (locals may have initialisers, and several
  declarators per line), `enum { A, B = 5 }` constants, functions with up to 6 parameters,
  prototypes, `...` in prototypes.
- **Statements:** `if`/`else`, `while`, `for` (including `for (int i = 0; ...)`), `break`,
  `continue`, `return`, `goto`, blocks.
- **Expressions:** `+ - * / %`, `& | ^ ~ << >>`, `== != < > <= >=`, `&& ||` (short circuit),
  `!`, unary `-`, `?:`, `=`, `+=`, `-=`, prefix/postfix `++`/`--`, `* &`, `[]`, calls, casts,
  `sizeof(type)`, integer/char/string literals (`\n \t \r \0` and escaped characters).
- **Preprocessor:**
  - `#include "file"`. The file name is relative to the current folder.
  - `#define NAME <intval>`. `<intval>` must be a decimal. No value becomes 0.
    Note: a `#define` that follows a function definition is not visible after it, so using it as an
    array size fails with "array size must be a constant". Put `#define` lines before the functions.
  - `#ifndef NAME`. One level deep only.
  - Every other `#` line is ignored.

Not supported: `struct`, `union`, `switch`, `do`, `typedef`, `unsigned`, `float`/`double`,
function pointers, initialised globals, array initialisers, `sizeof(expr)`, the comma operator,
compound assignment other than `+=` and `-=`, `#define` other than the simple version,
`/* */` comments (use `//`), empty `for` clauses (`for (;;)`; ues `while (1)`), and `(void)`
parameter lists (use `()`).

Other behaviours to know about:

- Single pass over the source, no type checking. Pointer arithmetic is scaled; everything else is
  64-bit, so `int` arithmetic does not wrap at 32 bits.
- Functions must be declared (a prototype or a definition) before they are called; calling an
  undeclared function is an error. Declaring a function and never defining it is only reported by
  fasm when something calls it.
- Limits: 2048 symbols (`SYM_MAX`) and 32768 bytes of symbol names, 4095 characters per string literal.
  Each function may have at most 32768 IR ops (`IR_MAX`) and 8 goto labels (`LABEL_MAX`); the
  string pool, the argument count and the number of symbols are also capped, and exceeding a
  limit is a compile error.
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
               | "goto" ID ";"
               | ID ":" stmt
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
NUM      ::= digit { digit } | "0x" hex-digit { hex-digit }
CHAR     ::= "'" ( any character | "\" any character ) "'"            \n \t \r \0 have their usual
                                                                      meaning, "\c" is c otherwise
STRING   ::= '"' { any character | "\" any character } '"'            at most 4095 characters
comment  ::= "//" up to the end of the line
directive::= include | define | ifndef
include  ::= "#include" '"' file '"'
define   ::= "#define" ID [ NUM ] (decimal numbers only)
ifndef   ::= "#ifndef" ID
```

The keywords are `if else while for return break continue goto int char long void enum sizeof`.
Operators and punctuation: `+ - * / % & | ^ ~ ! < > = ? : , ; ( ) [ ] { }`, `== != <= >= && ||`,
`<< >> ++ -- += -=` and `...`.

What the grammar does not say (these are checked later and reported as errors): the left side of an
assignment, `++`, `--` and `&` must be an lvalue; `*` and `[]` need a pointer; calls need a
declared function and at most 6 arguments; functions have at most 6 parameters; `break` and
`continue` need an enclosing loop; every `goto` needs a label defined in the same function, and a label
may be defined only once per function (at most 32 labels per function). Labels are not block-scoped
and do not share a namespace with variables.

## Runtime

The runtime is in `runtime.c`. A program gets it with `#include "runtime.c"` at the top. The name is
relative to the current folder (where you run `mcc`), and there is no include path, so `runtime.c`
must be available. A program without the include fails in fasm with `undefined symbol '_exit'`.

Provided: `read`, `write`, `open`, `close`, `lseek`, `exit`, `malloc`, `clock_gettime`, `strlen`, `strcmp`,
`strncmp`, `strcpy`, `printf`, `dprintf`, `timer`, `strEq`. Also provided, under their Linux names: the open flags
`O_RDONLY`, `O_WRONLY`, `O_RDWR`, `O_CREAT`, `O_TRUNC`; the modes `S_IRUSR`, `S_IWUSR`, `S_IRGRP`,
`S_IWGRP`, `S_IROTH`, `S_IWOTH`; `SEEK_SET`, `SEEK_END`; the clock `CLOCK_REALTIME`; and the syscall
numbers `SYS_*`.

- `open(path, flags, mode)` is the Linux `open` call. `mode` is only used when `flags` includes
  `O_CREAT`, and is a permission set such as `S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH` (0644).
  Combine flags with `|`, e.g. `O_WRONLY | O_CREAT | O_TRUNC` to create or overwrite a file.
- `malloc` is a bump allocator on `brk`; nothing is ever freed.
- `clock_gettime(clk, ts)` is the Linux call with `ts` as `long ts[2]` instead of `struct timespec`:
  `ts[0]` is seconds and `ts[1]` is nanoseconds. Use `CLOCK_REALTIME` for `clk`. It returns 0 on
  success, or the negative error code from the kernel (not -1 with `errno`).
- `printf` takes at most 5 arguments after the format.
- `dprintf` at most 4 (arg1 is the `fd`). `va_list`s: the arguments arrive in registers.
  Supported formats: `%d`, `%x`, `%X`, `%s`, `%c`, `%%`.
- Output to fd 1 (stdout) is buffered and flushed by `exit` (and when `main` returns).
  A crashing program loses its buffered output.
- Defined outside the `__MCC__` block (gcc builds also get these):
  - `timer()` returns the current `CLOCK_REALTIME` time in milliseconds as a `long`.
    It is built on `clock_gettime`. 
  - `strEq(a, b)` returns 1 if `strcmp(a, b)` returns 0 (meaning they are equal).
- Runtime names (`putCh`, `outBuf`, ...) are visible to your program, so don't reuse them.

## How mcc works

- **Three stages, no AST.** The parser turns each function into a list of IR instructions
  (`irOp`, `irA`, `irB`, `irC` in [mcc.h](mcc.h)). A second pass performs some simple
  optimizations on the IR (in [optimizer.c](optimizer.c)). The third pass walks the IR list and emits fasm code.
  The IR is in the `intermediate representation` section of [mcc.c](mcc.c), between the lexer and
  the parser.
- **Stack-machine IR.** Each instruction pops its operands and pushes its result. The instructions
  are `iPushLit`, `iAddrLocal`, `iAddrGlobal`, `iAddrStr`, `iPushLocal`, `iLoad`, `iStore`, `iPushTop`,
  `iSwap`, `iDrop`, `iBin`, `iNeg`, `iNot`, `iSext`, `iLabel`, `iJump`, `iJz`, `iJnz`,
  `iCall`, `iRet`, `iParam`, `iIncMem`, `iIncReg`, `iSubRsp`, `iSaveReg`, `iRestoreReg` and `iNoop`.
  `iIncMem` does `++`/`--` on the address it pops, as one `inc`/`dec`/`add` on memory. `iIncReg` does
  the same on a register parameter. The parser emits `iSubRsp`, `iSaveReg` and `iRestoreReg` for the
  frame, which set up and restore the callee-saved parameter registers. The optimiser creates
  `iIncLocal`, `iIncGlobal`, `iLoadGlobal`, `iJcc` (a compare and a conditional jump, with no 0/1
  value), `iJccLit` (the same with a literal, `cmp rax,imm`, or `test rax,rax` for 0), `iMulLit`
  (`imul rax,rax,imm`) and `iXor` (`xor reg,reg`); these are marked `(optimizer)` in
  [mcc.h](/home/chris/code/mcc/mcc.h). Operators follow
  C precedence (the parser's precedence climbing), and operands are pushed in source order, so
  `a + b * c` becomes `a`, `b`, `c`, multiply, add. `&&`/`||` short-circuit with `iJz`/`iJnz`.
- **Lvalues.** The parser tracks whether the value on top of the stack is an address (`lv`).
  `rv()` emits `iLoad` to turn an address into a value. Assignment and compound assignment use
  `iPushTop` and `iSwap` to keep the address for the store. `++`/`--` on a memory lvalue use
  `iIncMem`; on a register parameter they use `iIncReg`.
- **Optimiser.** `optimizeFunction` runs over one function's IR before it is emitted. It makes
  these peephole rewrites on adjacent instructions:
  - `iPushReg R` followed by `iPopReg R` (the same register) cancel. Both become `iNoop`.
  - `iPushReg R` followed by `iPopReg R2` (another register) becomes `iMovAB R2,R`.
  - `iPushLit v` followed by `iPopReg R` becomes `iMovALit R,v`. Any run of `iMovALit`, `iXor`,
    `iRestoreReg` and `iNoop` between them is skipped, and the pop is rewritten to `iMovALit` with the literal.
  - `iMovALit R,0` becomes `iXor R,R`, which zeroes the register.
  - `iPushReg R`, then any run of `iMovALit`, `iSaveReg` and `iRestoreReg` on registers other
    than `R`, then `iPopReg R` cancel the push and pop, since those ops do not touch `R` or the stack.
  - Code after an `iRet` or `iJump` is unreachable up to the next `iLabel`, so it becomes `iNoop`.
  - `iPushReg` or `iPushLit` followed by `iDrop` cancel, since the pushed value is discarded.
  - `iMovAB` into `rax` followed by `iJz`/`iJnz` on `rax` becomes a jump that tests the source
  register directly (`test rbx,rbx`), with the move removed.
  - `iAddrLocal` followed by `iLoad` becomes `iPushLocal`, so the value is loaded straight from the
    local (no `lea`). `iAddrGlobal` followed by `iLoad` becomes `iLoadGlobal`, which does the same for a global.
  - `iAddrLocal` or `iAddrGlobal` followed by `iIncMem` becomes `iIncLocal` or `iIncGlobal`, which
    does `++`/`--` directly on the variable. A pushed result that is dropped is removed first.
  - `iIncReg` followed by `iDrop` becomes a `++`/`--` that pushes nothing.
  - `xor rcx,rcx` followed by `iJcc` (a compare with rcx) becomes a compare with 0, emitted as
    `test rax,rax`.
  - `iIncMem` followed by `iPushReg` of the result (`rax`, or `rdx` for the old value) and then `iDrop` becomes
    an `iIncMem` that pushes nothing.
  - A comparison (`iBin` with `<`, `>`, `<=`, `>=`, `==`, `!=`) followed by `iJz`/`iJnz` on `rax` becomes one `iJcc`,
  which emits `cmp` and a conditional jump. The 0/1 result is never built.
  - An `iMovALit` into `rcx` followed by an `iJcc` becomes one `iJccLit`, which emits `cmp rax,imm` and the jump.
  This applies when the literal is in the range -2147483647..2147483647.
  - An `iMovALit` into `rcx` followed by an `iBin` `*` becomes one `iMulLit`, which emits `imul rax,rax,imm`. The same literal range applies.
  - Removed instructions become `iNoop`. Each rewrite prints a `;` comment into the assembly
  giving the rule and the IR index (for example `; push/pop ->noop at 12`). These comments are
  temporary and will be removed later.
- **Constant folding.** `binary` in the parser folds `a <op> b` when both operands are a single
  `iPushLit` and the result fits in an int and the operation cannot trap (no division by zero, shift
  counts 0..30). It emits one `iPushLit` in place of the operands and the `iBin`.
- **Register-level IR.** The parser calls `emit`, which expands each op into register-level entries
  (`iPushReg`, `iPopReg`, `iMovALit`, `iMovAB` and the other ops that work on `rax`, `rcx` and `rdx`).
  Every push and pop is therefore its own IR entry. The prologue
  (`push rbp; mov rbp,rsp; sub rsp,N`) and the return (`mov rsp,rbp; pop rbp; ret`) are explicit too.
- **Backend.** Scratch registers are `rax`, `rcx` and `rdx`, so the generated code pushes and pops
  intermediate values on the machine stack. There is no register allocation. The first three
  parameters of each function live in the callee-saved registers `rbx`, `r12` and `r13`. The
  prologue saves them in the frame and the return restores them. Parameters 4 to 6 stay in memory.
- **Types** are small integers: base type 1..4 (`char`, `int`, `long`, `void`) plus 8 per level of
  pointer.
- **Calls** follow the System V convention (up to 6 register arguments). Arguments are pushed in
  order, then popped into registers by `emit` before `iCall`. The stack is not re-aligned around calls,
  because the runtime uses no libc and no SSE instructions that need 16-byte alignment.
- **Symbols** (keywords, enum constants, globals, functions, then locals) share one table, which is
  popped back at the end of each scope.
- **Strings.** Each function has its own string pool. The bytes are emitted with `postpone` inside
  the function's `if used` block.
- **Output.** Each Function is  wrapped in `if used _name`. This makes fasm drop it when it is not   
  called (this is resolved over several assembler passes, so a chain of unused functions disappears
  entirely). Frame sizes are forward-referenced equates, and globals are placed at the end with
  `postpone`. Jumps use fasm's automatic short/near selection.
- **Executable layout.** One ELF segment is produced by fasm (`format ELF64 executable`); globals
  go in a separate zero-filled writable segment that takes no file space. The entry point is a
  small stub that calls `main(argc, argv)` and passes the result to `exit`.
