// mcc.h - declarations for mcc, a tiny self-hosting C-subset compiler.
// mcc reads one C file (following #include "file") and writes FASM (flat assembler) source for a
// standalone x86-64 Linux executable. The program includes runtime.c, so no libc is needed.
//
// The supported C subset is documented in README.md.

#ifndef __MCC_H__
#define __MCC_H__

// ---- libc (declared by hand: mcc has no system headers; runtime.c provides these) ----
int printf(char *fmt, ...);
int dprintf(int fd, char *fmt, ...);
int open(char *path, int flags, int mode);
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
    kIf, kElse, kWhile, kFor, kReturn, kBreak, kContinue, kGoto,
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
    SYM_NAMES_MAX = 32768, SYM_MAX = 2048, ARG_REGS_MAX = 6, REG_PARAMS_MAX = 3, REG_NAMES_MAX = 16,
    IR_MAX = 32768, IR_NAMES_MAX = 64, STR_POOL_MAX = 16384,
    LABEL_MAX = 8, LABEL_NAMES_MAX = 512  // goto labels per function; LABEL_MAX * TOK_NAME_MAX
};

// ---- lexer state ----
char *src, *incStack[INC_DEPTH_MAX];
int incDepth, tok, tokVal, tokLen;
char tokName[TOK_NAME_MAX];
char strBuf[STR_BUF_MAX];
int line;
// ---- symbol table (keywords, enum constants, globals, functions, then locals) ----
char symNames[SYM_NAMES_MAX]; // pool for the symbol names
int symNamesLen;              // number of bytes used in the symbol name pool
char *symName[SYM_MAX];       // name of the symbol
int symKind[SYM_MAX];         // kind of the symbol (sKw, sGlobal, sLocal, sEnum, sFunc)
int symType[SYM_MAX];         // type of the symbol (tChar, tInt, tLong, tVoid, or pointer)
int symVal[SYM_MAX];          // enum value, local offset, global size in bytes
int symArr[SYM_MAX];          // 1 indicates that the symbol is an array
int symParam[SYM_MAX];        // 1 for function parameters
int symReg[SYM_MAX];          // callee-saved register holding a parameter; 0 if it lives in the frame
int nsym;                     // number of symbols in the table

// ---- parser state ----
int ty;        // type of the last expression
int addrOf;    // 1 while parsing an operand of '&' that starts with an identifier
int lv;        // 1 if the last expression is an lvalue: the IR stack holds its address, not its value
int lvReg;     // if lv is set and this is nonzero, the lvalue is a register parameter and has no address
int labelCnt;  // counter for generating new labels
int locOff;    // bytes of locals allocated in the current function
int brkLbl;    // label to jump to for 'break' statements
int contLbl;   // label to jump to for 'continue' statements
int nSaved;    // callee-saved registers the current function saves in its frame
int savedOff[REG_PARAMS_MAX];    // their frame offsets
int argRegs[ARG_REGS_MAX];       // registers used for passing arguments
int calleeRegs[REG_PARAMS_MAX];  // registers holding the first REG_PARAMS_MAX parameters
char *regName[REG_NAMES_MAX];
char *regName8[REG_NAMES_MAX];
char *regName32[REG_NAMES_MAX];

// ---- goto labels: per function, kept apart from the block-scoped symbol table ----
char lblNames[LABEL_NAMES_MAX];  // LABEL_MAX names, TOK_NAME_MAX bytes each
int lblNum[LABEL_MAX];           // IR label number, from newLbl()
int lblDefined[LABEL_MAX];       // 1 once the label has been defined
int nLbls;                       // goto labels seen so far in the current function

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
    iMovALit,     // move literal value b to register a
    iMovAB,       // move value from register B to register A
    iLoad,        // pop an address, push the value of type a stored there
    iStore,       // pop a value, pop an address, store the value as type a, push the value
    iPushTop,     // [x] -> [x x]; copies the qword at [rsp] without touching rax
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
    iIncMem,      // pop an address; add delta b to the value of type a stored there;
                  // c: 0 pushes nothing, 1 pushes the new value, 2 pushes the old value
    iSubRsp,      // subtract a from rsp (frame setup)
    iSaveReg,     // store register a at rbp+b
    iRestoreReg,  // load register a from rbp+b
    iIncReg,      // add delta b to register a; c = type*4 + mode. After the add, the register is
                  // sign-extended from char or int (long and pointers are unchanged); mode 0 pushes
                  // nothing, 1 the new value, 2 the old
    iIncLocal,    // like iIncMem, but on the local at rbp+a; b is the delta and c = type*4 + mode (optimizer)
    iLoadGlobal,  // like iPushLocal, but for the global with symbol a (optimizer)
    iIncGlobal,   // like iIncLocal, but for the global with symbol a (optimizer)
    iJcc,         // compare rax with rcx using cmp op b; jump to label a when the result is c (optimizer)
    iJccLit,      // compare rax with literal b; jump to label a when rax <op> b holds, op is c (optimizer)
    iMulLit,      // rax = rax * literal b (optimizer)
    iNoop,        // no operation
};
enum {
    RAX, RCX, RDX, RBX, RSP, RBP, RSI, RDI, R8, R9, R10, R11, R12, R13, R14, R15
};
enum { INT32_MAX = 2147483647 };
int irLen, irOp[IR_MAX], irA[IR_MAX], irB[IR_MAX], irC[IR_MAX];
char *irNames[IR_NAMES_MAX];
char strPool[STR_POOL_MAX];   // string literals; iAddrStr refers to them
int strPoolLen;

// ---- functions ----
void fatal(char *msg);
void expect(int t);
int  isAlpha(int c);
int  isDigit(int c);
char *readFile(char *name);
int  addSym(char *name, int kind, int type, int val);
int  lookup(char *name);
void initSymbols();
void directive();
int  esc(int c);
int  two(int c, int d, int t);
void next();
int  sizeOf(int t);
int  isType(int t);
int  baseType();
int  stars(int t);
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
int  prec(int t);
int  labelAhead();
int  labelFor(char *name, int define);
void rv();
void scaleTop(int sz);
void arithOp(int op, int lt, int rt);
void incDec(int op, int post);
void call(int id);
void primary();
void postfixOps();
void unary();
void binary(int minPrec);
void expr();
void condJump(int target);
void localDecl();
void compound();
void stmt();
int  arrayDim();
void enumDecl();
void funcDecl(char *nm, int rt);
void topLevel();
void compileFile(char *path);
void asmStart();
void asmEnd();
int  BTWi(int n, int l, int h);
void setIR(int ir, int op, long a, long b, long c);
int  incResultReg(int c);
int  optimizeFunction();

#endif // __MCC_H__
