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

// ---- lexer state ----
char *src;
char *incStack[8];
int incDepth;
int tok;
int tokVal;
int tokLen;
char tokName[64];
char strBuf[4096];
int line;
int rtOnly;    // 1 while compiling just the runtime region of mcc.c

// ---- symbol table (keywords, enum constants, globals, functions, then locals) ----
char pool[131072];
int poolLen;
char *symName[2000];
int symKind[2000];
int symType[2000];
int symVal[2000];    // enum value, local offset, global size in bytes
int symArr[2000];
int nsym;

// ---- parser state ----
int ty;        // type of the last expression
int lv;        // 1 if the last expression is an lvalue: the IR stack holds its address, not its value
int labelCnt;
int locOff;    // bytes of locals allocated in the current function
int brkLbl;
int contLbl;
int argRegs[6];
char *regName[16];

// ---- intermediate representation ----
// The parser emits IR for one function at a time; emitFunction turns it into FASM once the body is
// parsed. The IR is for a stack machine: each op pops its operands and pushes its result, and a
// statement leaves the stack as it found it. Ops take up to three operands, a, b and c.
enum {
    iPushLit,     // push the literal value a
    iPushReg,     // push the register a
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
    iOver,        // [x y] -> [x y x]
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
    iNoop,        // no operation
};
enum {
    RAX, RCX, RDX, RBX, RSP, RBP, RSI, RDI, R8, R9, R10, R11, R12, R13, R14, R15
};
int irLen, irOp[65536], irA[65536], irB[65536], irC[65536];
char *irNames[64];
char strPool[262144];   // string literals; iAddrStr refers to them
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
void emitCall(int id, int n, int rt);
void emitOp(int i);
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
