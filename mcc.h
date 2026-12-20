// mcc.h - declarations for mcc, a tiny self-hosting C-subset compiler.
// mcc reads one C file (following #include "file"), builds three-address IR, and then writes
// FASM (flat assembler) source for a standalone x86-64 Linux executable. The runtime at the top of
// mcc.c is compiled in first, so no libc is needed.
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
    kIf, kElse, kWhile, kFor, kDo, kReturn, kBreak, kContinue,
    kInt, kChar, kLong, kVoid, kEnum, kSizeof, kRegister,
    kEq, kNe, kLe, kGe, kAnd, kOr, kShl, kShr, kInc, kDec,
    kAddEq, kSubEq, kMulEq, kDivEq, kModEq, kAndEq, kOrEq, kXorEq, kShlEq, kShrEq, kEllipsis
};

// symbol kinds
enum { sKw, sGlobal, sLocal, sEnum, sFunc };

// types: base type (1..4) + 8 per level of pointer, so t >= 8 means pointer
enum { tChar = 1, tLong, tVoid };

// ---- lexer state ----
char *src;
char *incStack[8];
int incDepth;
int tok;
long tokVal;
int tokLen;
char tokName[64];
char strBuf[4096];
int line;
int rtOnly;    // 1 while compiling just the runtime region of mcc.c

// ---- symbol table (keywords, enum constants, globals, functions, then locals) ----
// sizes of various tables
enum { strPoolMax = 262144, poolMax = 131072, symMax = 2000 };

char pool[poolMax];
char strPool[strPoolMax];
int poolLen, strPoolLen;
char *symName[symMax];
int symKind[symMax];
int symType[symMax];
int symVal[symMax];    // enum or #define value, local offset, global size in bytes
int symArr[symMax];
long symInit[symMax];  // initial value of a scalar global, if symHasInit is set
int symHasInit[symMax];
int nsym;

// ---- intermediate representation ----
// Each instruction is (op, dst, a, b, k) in the parallel arrays below; the meaning of each op is
// given by the comment on it. Values live in virtual registers (vregs), numbered per function.
enum {
    iConst = 1,  // dst = a                                  (a is a constant)
    iMov,        // dst = a
    iBin,        // dst = a <k> b                            (k is the operator token)
    iUn,         // dst = <k> a                              (k is '-', '~' or '!')
    iSext,       // dst = a sign-extended from k bytes (only 1, for char)
    iAddrLocal,  // dst = address of the local at rbp+a
    iAddrGlobal, // dst = address of the global with symbol number a
    iStrAddr,    // dst = address of the string data labelled a
    iLoad,       // dst = k-byte value at address a, sign-extended
    iStore,      // k-byte store of b to address a
    iCall,       // dst = call of symbol a; b indexes irArg, k arguments
    iLabel,      // label a
    iJmp,        // jump to label a
    iBz,         // jump to label b if vreg a is zero
    iBnz,        // jump to label b if vreg a is nonzero
    iRet,        // return vreg a (a is -1 for no value)
    iSpill,      // save parameter register a to rbp+b
    iFunc,       // start of function symbol a; b = locals bytes, k = vregs (set at the end)
    iFuncEnd,    // end of the function
    iData,       // string data: label a, k bytes from strPool at offset b
    iRmw         // add the constant b to the k-byte stack local at locAt, or (dst > 0) to global dst-1 (no register operands)
};

enum { irMax = 65536, irArgMax = 16384 };
int irOp[irMax], irDst[irMax];
long irA[irMax], irB[irMax], irK[irMax];
int irArg[irArgMax];      // vregs of call arguments
int irN, irArgN;

// The stack slots declared 'register' in each function. Set while the function is parsed (slotReg is
// reused by the next function), and read back when the function is optimized. regBase/regCnt are
// indexed by the function's iFunc op.
enum { regPoolMax = 65536 };
int regPool[regPoolMax];
int regBase[irMax], regCnt[irMax];
int regPoolN;

// For a load or store of a local that stays in memory: the local's rbp offset (0 otherwise). Such an op
// addresses the local directly, so it does not read its address vreg.
int locAt[irMax];
int cmpBr[irMax];                        // 1: a compare whose branch is emitted with it, 2: that branch

// For inlining: the labels of each function body are labFirst..labLast (indexed by its iFunc op), and
// symFn is the iFunc index + 1 of a function once its body is complete (0 until then).
int labFirst[irMax], labLast[irMax];
int symFn[symMax];

// ---- optimizer tables, reused for each function (indexed by vreg) ----
enum { opTblSz = 65536 };
int defCnt[opTblSz];  // number of ops that write the vreg
int useCnt[opTblSz];  // number of ops that read the vreg
int lastDef[opTblSz]; // position of the last op that writes the vreg, or -1
int copyAt[opTblSz];  // position of the mov that last set the vreg to a copy, or -1
int isK[opTblSz];     // 1 if the vreg is a constant with value kVal
long kVal[opTblSz];

// ---- local promotion tables, indexed by vreg. A promoted local lives in a callee-saved register.
// A local is named by its slot, -offset/8 (offsets are multiples of 8, so slot 1 is rbp-8).
enum { vregTblSz = 65536, slotsSz = 16384 };
int isAddr[vregTblSz];   // 1 if the vreg is the address of a local (set by iAddrLocal)
int addrSlot[vregTblSz]; // the slot of that local
int isBad[vregTblSz];    // 1 if the address escapes: used other than by a load or store, or an array
int okUse[vregTblSz];    // number of loads and stores that use the address
int slotReg[slotsSz];   // 1 if the local in this stack slot was declared 'register'
int homeReg[vregTblSz];  // -1, or the callee-saved register index (0..4) this vreg lives in
int offBad[slotsSz];    // 1 if a slot's address escapes, so the slot must stay in memory
int offUse[slotsSz];    // loads and stores of a slot; -1 once the slot is promoted
int tmpReg[opTblSz];   // -1, or 0/1 for scratch register r10/r11 holding this block-local vreg
int tmpDef[opTblSz];   // position of the op that writes the vreg, -1 if unwritten, -2 if not eligible
int tmpBlk[opTblSz];   // basic block of that op
int tmpCalls[opTblSz]; // calls up to and including that op
int tmpLast[opTblSz];  // position of the last op that reads the vreg, or -1
int homeSlot[5];      // slots promoted in the current function
int homeN;            // how many

// ---- code generator state ----
int ty;        // type of the expression just parsed
int vr;        // its vreg, or with lv set, the vreg holding the address of the lvalue
int lv;        // 1 if vr is the address of an lvalue of type ty
int nvreg;     // vregs used so far by the current function
int labelCnt;
int locOff;    // bytes of locals allocated in the current function
int brkLbl;
int contLbl;
int argRegs[6];
char *regName[10];
int curLoc;    // back end: locals bytes of the function being printed
int curVregs;  // back end: vregs of that function, including the homes
int raxSet;    // rax holds raxVreg, because the op before it skipped that vreg's store
int raxVreg;
int heldSet;   // the same, as seen by the current op
int heldVreg;
int elideSet;  // the current op's result is not stored: the next op reads it from rax
int elideVreg;
int fwdSet;    // the current op's result is in rax when it ends, and the next op reads it from rax first
int curHomes;  // back end: how many of those vregs are homes (promoted locals)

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
int emit(int op, int dst, long a, long b, int k);
int newV();
int newLbl();
int constV(long v);
int binV(int op, int a, int b);
int unV(int op, int a);
int scaleV(int v, int sz);
int isCmp(int op);
int arithV(int op, int a, int lt, int b, int rt);
int loadV(int t, int addr);
void storeV(int t, int addr, int v);
int addrLocal(long off, int arr);
int addrGlobal(int id);
int extV(int t, int a);
int rvalue();
void promoteLocals(int f, int e, int n);
void allocTemps(int f, int nv);
void tmpUse(int v, int i, int blk, int calls);
void optimizeFunc(int f);
int foldOk(int op, long b);
long foldBin(int op, long a, long b);
long foldUn(int op, long a);
int writesDst(int op);
int readsA(int i);
int readsB(int i);
int isPure(int i);
void makeConst(int i, long v);
void foldFunc(int f, int e, int n);
void removeDead(int f, int e, int n);
void setVal(int v, int t);
void setLv(int addr, int t);
void lbl(int n);
void jump(int n);
void jz(int n);
int call(int id);
void primary();
void incDec(int op, int post);
void postfixOps();
int prec(int t);
void unary();
void binary(int minPrec);
void assign();
void expr();
void condJump(int target);
int arraySize();
void localDecl();
void compound();
void stmt();
void enumDecl();
void funcDecl(char *nm, int rt);
void topLevel();
void compileFile(char *path);
char *loadOp(int s);
char *sizeName(int s);
char *condName(int op);
void ins(char *s);
void slot(int v);
void loadR(char *reg, int v);
void storeR(int v, char *reg);
void asmBin(int i);
void asmUn(int i);
void asmSext(int i);
void asmLoad(int i);
void asmStore(int i);
void asmCall(int i);
void asmRet(int i);
void asmFunc(int i);
void asmData(int i);
void asmOp(int i);
void emitProgram();
