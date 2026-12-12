// mcc.h - declarations for mcc, a tiny self-hosting C-subset compiler.
// mcc reads one C file (following #include "file") and writes a standalone x86-64 Linux ELF
// executable. The runtime at the top of mcc.c is compiled in first, so no libc is needed.
//
// The supported C subset is documented in README.md.

// ---- libc (declared by hand: mcc has no system headers; the runtime in mcc.c provides these under mcc) ----
int printf(char *fmt, ...);
int sprintf(char *buf, char *fmt, ...);
int dprintf(int fd, char *fmt, ...);
int open(char *path, int flags, int mode);
int close(int fd);
long read(int fd, void *buf, long n);
long write(int fd, void *buf, long n);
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
int symVal[2000];
int symArr[2000];
int nsym;

// ---- code generator state ----
int ty;        // type of the last expression
int vk;        // where the value of the expression just parsed is (see "operand states" in mcc.c)
long vVal;     // its offset, address, constant or flag condition, depending on vk
int labelCnt;
int locOff;    // bytes of locals allocated in the current function
int brkLbl;
int contLbl;
int argRegs[6];
int listing;            // 1 (-S) while the user's program is compiled: also print the assembly
char *regName[16];
char lnBuf[256];        // listing: the line being formatted, and the one held back
char pendBuf[256];
int hasPend;
char memBuf[32];

// ---- output image ----
char code[1000000];     // machine code, mapped at 0x400000
int codeLen;
char strData[262144];   // string literals, mapped at 0x500000
int strLen;
int bssLen;             // bytes of globals, mapped zero-filled at 0x600000
int lblPos[100000];     // code offset of each label
int fixSite[100000];    // code offsets of 32-bit displacements to patch ...
int fixTgt[100000];     // ... and what they refer to (see fixup())
int nfix;
char hdr[232];          // ELF header + 3 program headers
char zeros[4096];

// ---- functions ----
void fatal(char *msg);
void expect(int t);
int isAlpha(int c);
int isDigit(int c);
char *readFile(char *name);
int addSym(char *name, int kind, int type, int val);
int lookup(char *name);
void directive();
int esc(int c);
void next();
int sizeOf(int t);
int isType(int t);
int baseType();
int stars(int t);
void b1(int x);
void b2(int a, int b);
void b3(int a, int b, int c);
void b4(int a, int b, int c, int d);
void d32(int x);
void put32(int at, int x);
char *rn(int r);
char *sizeName(int s);
char *loadOp(int s);
char *opName(int ext);
char *ccName(int cc);
void lstOut(char *pre, char *fmt, long a, long b, long c, long d);
void lstFlush();
void lstDrop();
void lst(char *fmt, long a, long b, long c);
void ins(char *s);
char *memText(int k, long off);
void lstStr();
int newLbl();
void lbl(int n);
void fixup(int tgt);
void jump(int n);
void jcc(int cc, int n);
void cmp0();
void jz(int n);
void movRR(int dst, int src);
void movImm(int r, int v);
void leaLocal(int r, int off);
void pushR(int r);
void popR(int r);
void alu(int opc);
void setcc(int cc);
void scaleReg(int r, int sz);
void leaveRet();
void load(int t);
void store(int t);
int isLval();
void memRef(int k, int r, long off);
void varLoad(int t, int k, long off, int r);
void varStore(int t, int k, long off);
void aluImm(int ext, long v);
void toRcx();
void toAddr();
void rv();
int log2Exact(long v);
int fold(int op, long a, long b);
void arith(int op, int lt, int rt, int imm, long iv);
void rightOp(int op, int lt, int rt);
void divide();
void signExt(int t);
int prec(int t);
void call(int id);
void primary();
void incDec(int op, int post);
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
void putLE(int at, long v, int n);
void phdr(int at, int flags, long off, long vaddr, long size, long memSize);
void writeElf(char *outPath);
void initSyms();
