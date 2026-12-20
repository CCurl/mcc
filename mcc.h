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

// ---- code generator state ----
int ty;        // type of the last expression
int vk;        // where the value of the expression just parsed is (see "operand states" in mcc.c)
long vVal;     // its offset, symbol number, constant or flag condition, depending on vk
int owed;      // 1 while a "push rax" has been requested but not yet printed
int labelCnt;
int locOff;    // bytes of locals allocated in the current function
int brkLbl;
int contLbl;
int argRegs[6];
char *regName[10];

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
char *rn(int r);
char *sizeName(int s);
char *loadOp(int s);
char *aluName(int op);
char *ccName(int cc);
void flushPush();
void pushLater();
void lst(char *fmt, long a, long b, long c);
void ins(char *s);
void printMem(int k, long off);
int newLbl();
void lbl(int n);
void jump(int n);
void jcc(int cc, int n);
void cmp0();
void movRR(int dst, int src);
void movImm(int r, long v);
void pushR(int r);
void popR(int r);
void alu(char *op);
void aluImm(char *op, long v);
void setcc(int cc);
void scaleReg(int r, int sz);
void leaveRet();
void load(int t);
void store(int t);
int isLval();
void varLoad(int t, int k, long off, int r);
void varStore(int t, int k, long off);
void leaVar(int r, int k, long off);
void toRcx();
void toAddr();
void rv();
void jz(int n);
int log2Exact(long v);
int fold(int op, long a, long b);
void divide();
void arith(int op, int lt, int rt, int imm, long iv);
void rightOp(int op, int lt, int rt);
int prec(int t);
void signExt(int t);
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
void initSyms();
