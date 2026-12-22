// mcc.h - declarations for mcc, a tiny self-hosting C-subset compiler.
// mcc reads one C file (following #include "file") and writes FASM (flat assembler) source for a
// standalone x86-64 Linux executable. The runtime at the top of mcc.c is compiled in first, so no
// libc is needed.
//
// The supported C subset is documented in README.md.

// ---- libc (declared by hand: mcc has no system headers; the runtime in mcc.c provides these under mcc) ----
int printf(char *fmt, ...);
int dprintf(int fd, char *fmt, ...);
int open(char *path, int flags);
int close(int fd);
long read(int fd, void *buf, long n);
long lseek(int fd, long off, int whence);
void *malloc(long n);
void exit(int code);
long strlen(char *s);
int strcmp(char *a, char *b);
int strncmp(char *a, char *b, long n);
char *strcpy(char *dst, char *src);

// ---- tokens: single-character tokens are their own ASCII code ----
enum {
    kEof = 128, kNum, kId, kStr,
    kIf, kElse, kWhile, kFor, kReturn, kBreak, kContinue,
    kInt, kChar, kLong, kVoid, kEnum, kSizeof,
    kEq, kNe, kLe, kGe, kAnd, kOr, kShl, kShr, kInc, kDec, kAddEq, kSubEq, kEllipsis
};

// symbol kinds
enum { sKw, sGlobal, sLocal, sEnum, sFunc };

// types: base type (1..4) + 8 per level of pointer, so t >= 8 means pointer
enum { tChar = 1, tInt, tLong, tVoid };

// ---- capacities of the global arrays ----
enum {
    INC_DEPTH_MAX = 8, TOK_NAME_MAX = 64, STR_BUF_MAX = 4096,
    POOL_MAX = 131072, SYM_MAX = 2000, ARG_REGS_MAX = 6, REG_NAMES_MAX = 16,
    IR_MAX = 65536, IR_NAMES_MAX = 64, STR_POOL_MAX = 262144
};

// ---- lexer state ----
char *src, *incStack[INC_DEPTH_MAX];
int incDepth, tok, tokVal, tokLen;
char tokName[TOK_NAME_MAX];
char strBuf[STR_BUF_MAX];
int line;
int rtOnly;    // 1 while compiling just the runtime region of mcc.c

// ---- symbol table (keywords, enum constants, globals, functions, then locals) ----
char pool[POOL_MAX];
int poolLen;
char *symName[SYM_MAX];
int symKind[SYM_MAX];
int symType[SYM_MAX];
int symVal[SYM_MAX];    // enum value, local offset, global size in bytes
int symArr[SYM_MAX];
int nsym;

// ---- parser state ----
int ty;        // type of the last expression
int lv;        // 1 if the last expression is an lvalue: the IR stack holds its address, not its value
int labelCnt;
int locOff;    // bytes of locals allocated in the current function
int brkLbl;
int contLbl;
int argRegs[ARG_REGS_MAX];
char *regName[REG_NAMES_MAX];

// ---- intermediate representation ----
// The parser emits IR for one function at a time; emitFunction turns it into FASM once the body is
// parsed. The IR is for a stack machine: each op pops its operands and pushes its result, and a
// statement leaves the stack as it found it. Ops take up to three operands, a, b and c.
enum {
    iPushLit,     // push the literal value a
    iPushReg,     // push the register a
    iPopReg,      // pop the top into register a
    iAddrLocal,   // push the address of the local at rbp+a (a is negative)
    iAddrGlobal,  // push the address of the global with symbol number a
    iAddrStr,     // push the address of string label a; its bytes are strPool[b .. b+c-1] (a 0 byte follows them)
    iPushLocal,   // push the value of type b stored in the local at rbp+a
    iPushGlobal,  // push the value of type b stored in the global with symbol number a
    iMovALit,     // move literal value b to register a
    iMovAB,       // move value from register B to register A
    iLoad,        // pop an address, push the value of type a stored there
    iStore,       // pop a value, pop an address, store the value as type a, push the value
    iDup,         // [x] -> [x x]
    iSwap,        // [x y] -> [y x]
    iDrop,        // [x] -> []
    iBin,         // pop right and left, push left <a> right; a is an operator token
    iNeg,         // negate the top
    iNot,         // bitwise complement of the top
    iSext,        // sign-extend the top as type a
    iLabel,       // label a
    iJump,        // jump to label a
    iJz,          // pop; jump to label a if it was zero
    iJnz,         // pop; jump to label a if it was nonzero
    iCall,        // call the function with symbol number a; b arguments are on the stack (first one deepest);
                  // c is the return type; push the result
    iRet,         // pop; return it
    iParam,       // store argument register b into the parameter at rbp+a
    iIncMem,      // pop an address; add delta b to the value of type a stored there; c: 0 pushes nothing,
                  // 1 pushes the new value, 2 pushes the old value
    iNoop,        // no operation
    iSubRsp,      // subtract a from rsp (frame setup, lowered IR only)
    iPushTop,     // push the qword at [rsp] (lowered IR only; a copy of the top of stack)
};
enum {
    RAX, RCX, RDX, RBX, RSP, RBP, RSI, RDI, R8, R9, R10, R11, R12, R13, R14, R15
};
int irLen, irOp[IR_MAX], irA[IR_MAX], irB[IR_MAX], irC[IR_MAX];
char *irNames[IR_NAMES_MAX];
char strPool[STR_POOL_MAX];   // string literals; iAddrStr refers to them
int strPoolLen;

// ---- functions ----
void fatal(char *msg);
void expect(int t);
int isAlpha(int c);
int isDigit(int c);
char *readFile(char *name);
int addSym(char *name, int kind, int type, int val);
int lookup(char *name);
void initSyms();
void directive();
int esc(int c);
int two(int c, int d, int t);
void next();
int sizeOf(int t);
int isType(int t);
int baseType();
int stars(int t);
void emit(int op, long a, long b, long c);
char *rn(int r);
char *sizeName(int s);
char *loadOp(int s);
char *aluName(int op);
char *cmpName(int op);
void ins(char *s);
void signExt(int t);
void emitBin(int op);
void emitCall(int id, int rt);
void emitOp(int op, long a, long b, long c);
void emitString(long label, long off, long len);
void emitFunction(int id);
int prec(int t);
void rv();
void scaleTop(int sz);
void arithOp(int op, int lt, int rt);
void incDec(int op, int post);
void call(int id);
void primary();
void postfixOps();
void unary();
void binary(int minPrec);
void assign();
void expr();
void condJump(int target);
void localDecl();
void compound();
void stmt();
void enumDecl();
void funcDecl(char *nm, int rt);
void topLevel();
void compileFile(char *path);
