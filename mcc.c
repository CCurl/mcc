// mcc.c - a tiny self-hosting C-subset compiler. See README.md for the supported subset.
// mcc writes FASM (flat assembler) source for a standalone Linux x86-64 executable.
// Bootstrap:  gcc -w -o mcc0 mcc.c   (mcc0 uses libc; the programs it compiles use the runtime below)
//             ./mcc0 mcc.c > mcc1.asm && fasm mcc1.asm mcc1 && chmod +x mcc1
// Use:        ./mcc prog.c > prog.asm && fasm prog.asm prog && chmod +x prog
//
// The runtime below (Linux x86-64, no libc) is only seen by mcc, never by gcc. mcc compiles
// this region of its own source file (found next to the executable) in front of every program;
// when the program is mcc.c itself the region is skipped, since it is already there.
// There are no va_lists, so printf accepts at most 5 arguments after the format and dprintf at
// most 4 (they arrive in registers). The only non-C code is the _syscall stub made by main().
#ifdef __MCC__
long syscall(long n, long a, long b, long c);

char outBuf[65536];
int outLen;
long heapEnd;

long write(int fd, char *buf, long n) { return syscall(1, fd, buf, n); }
long read(int fd, char *buf, long n) { return syscall(0, fd, buf, n); }
int open(char *path, int flags) { return syscall(2, path, flags, 0); }
int close(int fd) { return syscall(3, fd, 0, 0); }
long lseek(int fd, long off, int whence) { return syscall(8, fd, off, whence); }

void flushOut() {
    if (outLen > 0) write(1, outBuf, outLen);
    outLen = 0;
}

void exit(int code) {
    flushOut();
    syscall(60, code, 0, 0);
}

// bump allocator on top of brk; memory is never freed
void *malloc(long n) {
    long p;
    if (heapEnd == 0) heapEnd = syscall(12, 0, 0, 0);
    p = heapEnd;
    heapEnd = p + ((n + 15) & ~15);
    syscall(12, heapEnd, 0, 0);
    return p;
}

long strlen(char *s) {
    long n = 0;
    while (s[n]) n++;
    return n;
}

int strcmp(char *a, char *b) {
    while (*a && *a == *b) { a++; b++; }
    return *a - *b;
}

int strncmp(char *a, char *b, long n) {
    while (n > 0 && *a && *a == *b) { a++; b++; n--; }
    if (n == 0) return 0;
    return *a - *b;
}

char *strcpy(char *d, char *s) {
    char *r = d;
    while (*s) *d++ = *s++;
    *d = 0;
    return r;
}

// stdout is buffered (flushed by exit); other fds are written byte by byte
void putCh(int fd, int c) {
    char ch = c;
    if (fd != 1) { write(fd, &ch, 1); return; }
    if (outLen >= 65536) flushOut();
    outBuf[outLen++] = c;
}

void putNum(int fd, long v) {
    char tmp[24];
    int n = 0;
    if (v < 0) { putCh(fd, '-'); v = -v; }
    if (v == 0) putCh(fd, '0');
    while (v > 0) { tmp[n++] = '0' + v % 10; v = v / 10; }
    while (n > 0) putCh(fd, tmp[--n]);
}

// supports %d (also %ld), %s, %c and %%
void vfmt(int fd, char *f, long *args) {
    int n = 0;
    char *s;
    while (*f) {
        if (*f != '%') { putCh(fd, *f++); continue; }
        f++;
        if (*f == 'l') f++;
        if (*f == 'd') putNum(fd, args[n++]);
        else if (*f == 's') {
            s = (char *)args[n++];
            while (*s) putCh(fd, *s++);
        }
        else if (*f == 'c') putCh(fd, args[n++]);
        else putCh(fd, *f);
        f++;
    }
}

int printf(char *fmt, long a, long b, long c, long d, long e) {
    long args[5];
    args[0] = a; args[1] = b; args[2] = c; args[3] = d; args[4] = e;
    vfmt(1, fmt, args);
    return 0;
}

int dprintf(int fd, char *fmt, long a, long b, long c, long d) {
    long args[4];
    args[0] = a; args[1] = b; args[2] = c; args[3] = d;
    vfmt(fd, fmt, args);
    return 0;
}
#endrt
#endif

#include "mcc.h"

// ---------------------------------------------------------------- utilities

void fatal(char *msg) {
    dprintf(2, "mcc: line %d: %s\n", line, msg);
    exit(1);
}

void expect(int t) {
    if (tok != t) {
        dprintf(2, "mcc: line %d: expected token %d ('%c'), found token %d\n", line, t, t, tok);
        exit(1);
    }
    next();
}

int isAlpha(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
int isDigit(int c) { return c >= '0' && c <= '9'; }

char *readFile(char *name) {
    int fd = open(name, 0);
    long n;
    char *buf;
    if (fd < 0) {
        dprintf(2, "mcc: cannot open %s\n", name);
        exit(1);
    }
    n = lseek(fd, 0, 2);
    lseek(fd, 0, 0);
    buf = malloc(n + 1);
    n = read(fd, buf, n);
    buf[n] = 0;
    close(fd);
    return buf;
}

int addSym(char *name, int kind, int type, int val) {
    if (nsym >= 2000 || poolLen + strlen(name) + 1 >= 131072) fatal("symbol table full");
    strcpy(pool + poolLen, name);
    symName[nsym] = pool + poolLen;
    poolLen += strlen(name) + 1;
    symKind[nsym] = kind;
    symType[nsym] = type;
    symVal[nsym] = val;
    symArr[nsym] = 0;
    return nsym++;
}

int lookup(char *name) {
    int i;
    for (i = nsym - 1; i >= 0; i--)
        if (strcmp(symName[i], name) == 0) return i;
    return -1;
}

void initSyms() {
    // register numbers: 0 rax, 1 rcx, 2 rdx, 4 rsp, 5 rbp, 6 rsi, 7 rdi, 8 r8, 9 r9
    regName[0] = "rax"; regName[1] = "rcx"; regName[2] = "rdx"; regName[3] = "rbx";
    regName[4] = "rsp"; regName[5] = "rbp"; regName[6] = "rsi"; regName[7] = "rdi";
    regName[8] = "r8";  regName[9] = "r9";
    argRegs[0] = 7; argRegs[1] = 6; argRegs[2] = 2;     // rdi rsi rdx rcx r8 r9
    argRegs[3] = 1; argRegs[4] = 8; argRegs[5] = 9;
    addSym("if", sKw, 0, kIf);         addSym("else", sKw, 0, kElse);
    addSym("while", sKw, 0, kWhile);   addSym("for", sKw, 0, kFor);
    addSym("return", sKw, 0, kReturn); addSym("break", sKw, 0, kBreak);
    addSym("continue", sKw, 0, kContinue);
    addSym("int", sKw, 0, kInt);       addSym("char", sKw, 0, kChar);
    addSym("long", sKw, 0, kLong);     addSym("void", sKw, 0, kVoid);
    addSym("enum", sKw, 0, kEnum);     addSym("sizeof", sKw, 0, kSizeof);
}

// ---------------------------------------------------------------- lexer

// '#include "file"' is followed; every other directive (incl. <...> includes) is ignored.
void directive() {
    char name[256];
    int n = 0;
    src++;
    if (strncmp(src, "include \"", 9) == 0) {
        src += 9;
        while (*src && *src != '"') name[n++] = *src++;
        name[n] = 0;
        while (*src && *src != '\n') src++;
        if (incDepth >= 8) fatal("includes nested too deeply");
        incStack[incDepth++] = src;
        src = readFile(name);
    } else if (rtOnly && strncmp(src, "endrt", 5) == 0) {
        src = "";
    } else if (!rtOnly && strncmp(src, "ifdef __MCC__", 13) == 0) {
        // the runtime region: already compiled in front of the program, so skip it
        while (*src && strncmp(src, "#endif", 6) != 0) {
            if (*src == '\n') line++;
            src++;
        }
        while (*src && *src != '\n') src++;
    } else {
        while (*src && *src != '\n') src++;
    }
}

int esc(int c) {
    if (c == 'n') return 10;
    if (c == 't') return 9;
    if (c == 'r') return 13;
    if (c == '0') return 0;
    return c;
}

int two(int c, int d, int t) {
    if (src[0] == c && src[1] == d) {
        tok = t;
        src += 2;
        return 1;
    }
    return 0;
}

void next() {
    int c, n, id;
    while (1) {
        c = *src;
        if (c == '\n') { line++; src++; }
        else if (c == ' ' || c == '\t' || c == '\r') src++;
        else if (c == '/' && src[1] == '/') { while (*src && *src != '\n') src++; }
        else if (c == '#') directive();
        else if (c == 0 && incDepth > 0) src = incStack[--incDepth];
        else break;
    }
    if (c == 0) { tok = kEof; return; }
    if (isAlpha(c)) {
        n = 0;
        while (isAlpha(*src) || isDigit(*src)) {
            if (n >= 63) fatal("identifier too long");
            tokName[n++] = *src++;
        }
        tokName[n] = 0;
        id = lookup(tokName);
        tok = (id >= 0 && symKind[id] == sKw) ? symVal[id] : kId;
        return;
    }
    if (isDigit(c)) {
        tokVal = 0;
        if (c == '0' && src[1] == 'x') {
            src += 2;
            while (isDigit(*src) || ((*src | 32) >= 'a' && (*src | 32) <= 'f')) {
                n = *src++;
                tokVal = tokVal * 16 + (n <= '9' ? n - '0' : (n | 32) - 'a' + 10);
            }
        } else
            while (isDigit(*src)) tokVal = tokVal * 10 + *src++ - '0';
        tok = kNum;
        return;
    }
    if (c == '\'') {
        src++;
        tokVal = *src++;
        if (tokVal == '\\') tokVal = esc(*src++);
        src++;
        tok = kNum;
        return;
    }
    if (c == '"') {
        src++;
        n = 0;
        while (*src != '"') {
            if (*src == 0 || n >= 4095) fatal("bad string literal");
            c = *src++;
            if (c == '\\') c = esc(*src++);
            strBuf[n++] = c;
        }
        src++;
        tokLen = n;
        tok = kStr;
        return;
    }
    if (c == '.' && src[1] == '.' && src[2] == '.') { src += 3; tok = kEllipsis; return; }
    if (two('=', '=', kEq) || two('!', '=', kNe) || two('<', '=', kLe) || two('>', '=', kGe) ||
            two('&', '&', kAnd) || two('|', '|', kOr) || two('<', '<', kShl) || two('>', '>', kShr) ||
            two('+', '+', kInc) || two('-', '-', kDec) || two('+', '=', kAddEq) || two('-', '=', kSubEq))
        return;
    tok = c;
    src++;
}

// ---------------------------------------------------------------- types

int sizeOf(int t) {
    if (t >= 8) return 8;
    if (t == tChar) return 1;
    if (t == tInt) return 4;
    if (t == tLong) return 8;
    return 1;
}

int isType(int t) { return t == kInt || t == kChar || t == kLong || t == kVoid; }

int baseType() {
    int t = 0;
    if (tok == kChar) t = tChar;
    else if (tok == kInt) t = tInt;
    else if (tok == kLong) t = tLong;
    else if (tok == kVoid) t = tVoid;
    else fatal("type expected");
    next();
    return t;
}

int stars(int t) {
    while (tok == '*') { t += 8; next(); }
    return t;
}

// ---------------------------------------------------------------- output
// The output is FASM source. Every C function and global gets a "_" prefix, so it cannot collide
// with an assembler keyword; locals are named by equates (l_<name>_<offset> = -<offset>); each
// function is wrapped in "if used", so FASM drops the ones nothing calls; string data and globals
// are placed at the end with 'postpone'.

char *rn(int r) { return regName[r]; }
char *sizeName(int s) { return s == 1 ? "byte" : s == 4 ? "dword" : "qword"; }
char *loadOp(int s) { return s == 1 ? "movsx" : s == 4 ? "movsxd" : "mov"; }

char *aluName(int op) {
    if (op == '+') return "add";
    if (op == '-') return "sub";
    if (op == '&') return "and";
    if (op == '|') return "or";
    return "xor";
}

char *ccName(int cc) {                           // condition named by a jcc opcode
    if (cc == 0x84) return "e";
    if (cc == 0x8C) return "l";
    if (cc == 0x8D) return "ge";
    if (cc == 0x8E) return "le";
    if (cc == 0x8F) return "g";
    return "ne";
}

// A "push rax" can be owed: it is only printed if some instruction is printed before it is
// cancelled (owed = 0). That way the push around a simple right operand never appears.
void flushPush() {
    if (owed) {
        owed = 0;
        printf("\tpush rax\n");
    }
}
void pushLater() {
    flushPush();
    owed = 1;
}

void lst(char *fmt, long a, long b, long c) {   // print one instruction
    flushPush();
    printf("\t");
    printf(fmt, a, b, c);
    printf("\n");
}
void ins(char *s) { lst(s, 0, 0, 0); }

// "[rbp+l_x_24]" for a local, "[_g]" for a global (off is then its symbol number)
void printMem(int k, long off) {
    int i;
    if (k == 3) { printf("[_%s]", symName[off]); return; }
    for (i = nsym - 1; i >= 0; i--)
        if (symKind[i] == sLocal && symVal[i] == off && symName[i][0]) {
            printf("[rbp+l_%s_%d]", symName[i], -off);
            return;
        }
    printf("[rbp%d]", off);
}

int newLbl() { return ++labelCnt; }
void lbl(int n) {
    flushPush();
    printf("L%d:\n", n);
}
void jump(int n) { lst("jmp L%d", n, 0, 0); }
void jcc(int cc, int n) { lst("j%s L%d", ccName(cc), n, 0); }   // cc: 0x84 je, 0x85 jne, ...
void cmp0() { ins("test rax,rax"); }

void movRR(int dst, int src) { lst("mov %s,%s", rn(dst), rn(src), 0); }
void movImm(int r, long v) {                     // r is rax or rcx; mov eax,v is shorter for v >= 0
    if (v >= 0) lst("mov %s,%d", r == 0 ? "eax" : "ecx", v, 0);
    else lst("mov %s,%d", rn(r), v, 0);
}
void pushR(int r) { lst("push %s", rn(r), 0, 0); }
void popR(int r) { lst("pop %s", rn(r), 0, 0); }
void alu(char *op) { lst("%s rax,rcx", op, 0, 0); }
void aluImm(char *op, long v) { lst("%s rax,%d", op, v, 0); }
void setcc(int cc) {                             // al = flag, zero-extended into rax
    lst("set%s al", ccName(cc), 0, 0);
    ins("movzx rax,al");
}
void scaleReg(int r, int sz) {
    if (sz > 1) lst("imul %s,%s,%d", rn(r), rn(r), sz);
}
void leaveRet() { ins("leave"); ins("ret"); }

// load/store go through [rax] / [rdx] according to the size of type t
void load(int t) {
    int s = sizeOf(t);
    lst("%s rax,%s [rax]", loadOp(s), sizeName(s), 0);
}

void store(int t) {
    int s = sizeOf(t);
    lst("mov %s [rdx],%s", sizeName(s), s == 1 ? "al" : s == 4 ? "eax" : "rax", 0);
}

// ---- operand states ----
// The value of the expression just parsed is described by vk (and vVal, ty):
//   0  in rax
//   1  an lvalue whose address is in rax
//   2  an lvalue: the local variable at [rbp+vVal]
//   3  an lvalue: the global variable with symbol number vVal
//   4  the constant vVal
//   5  in the flags; vVal is the jcc opcode that is taken when the value is true
// States 2-5 have emitted no code yet, so simple operands cost no registers and no push/pop,
// constants fold, and comparisons feed conditional jumps directly. rv() puts the value in rax.

int isLval() { return vk >= 1 && vk <= 3; }

// register r (0 rax, 1 rcx) = variable of type t
void varLoad(int t, int k, long off, int r) {
    int s = sizeOf(t);
    flushPush();
    printf("\t%s %s,%s ", loadOp(s), rn(r), sizeName(s));
    printMem(k, off);
    printf("\n");
}

// variable of type t = rax
void varStore(int t, int k, long off) {
    int s = sizeOf(t);
    flushPush();
    printf("\tmov %s ", sizeName(s));
    printMem(k, off);
    printf(",%s\n", s == 1 ? "al" : s == 4 ? "eax" : "rax");
}

void leaVar(int r, int k, long off) {
    flushPush();
    printf("\tlea %s,", rn(r));
    printMem(k, off);
    printf("\n");
}

// load a pending variable or constant (vk 2-4) into rcx
void toRcx() {
    if (vk == 4) movImm(1, vVal);
    else varLoad(ty, vk, vVal, 1);
    vk = 0;
}

// make the address of a pending variable available in rax
void toAddr() {
    if (vk == 2 || vk == 3) leaVar(0, vk, vVal);
    vk = 1;
}

// put the value of the pending expression in rax
void rv() {
    if (vk == 1) load(ty);
    else if (vk == 2 || vk == 3) varLoad(ty, vk, vVal, 0);
    else if (vk == 4) movImm(0, vVal);
    else if (vk == 5) { setcc(vVal); ty = tInt; }
    vk = 0;
}

// jump to label n if the pending value is zero
void jz(int n) {
    if (vk == 5) jcc(vVal ^ 1, n);
    else if (vk == 4) { if (vVal == 0) jump(n); }
    else { rv(); cmp0(); jcc(0x84, n); }
    vk = 0;
}

// ---------------------------------------------------------------- expressions

int log2Exact(long v) {
    int k;
    for (k = 0; k < 31; k++)
        if (v == (1 << k)) return k;
    return -1;
}

// constant folding: leaves a <op> b in vVal (vk = 4); returns 0 if it can't be folded
int fold(int op, long a, long b) {
    long r;
    if (op == '+') r = a + b;
    else if (op == '-') r = a - b;
    else if (op == '*') r = a * b;
    else if (op == '/' && b != 0) r = a / b;
    else if (op == '%' && b != 0) r = a % b;
    else if (op == '&') r = a & b;
    else if (op == '|') r = a | b;
    else if (op == '^') r = a ^ b;
    else if (op == kShl && b >= 0 && b < 32) r = a << b;
    else if (op == kShr && b >= 0 && b < 32) r = a >> b;
    else if (op == '<') r = a < b;
    else if (op == '>') r = a > b;
    else if (op == kLe) r = a <= b;
    else if (op == kGe) r = a >= b;
    else if (op == kEq) r = a == b;
    else if (op == kNe) r = a != b;
    else return 0;
    if (r != (int)r) return 0;
    vk = 4;
    vVal = r;
    return 1;
}

void divide() {
    ins("cqo");
    ins("idiv rcx");
}

// rax = rax <op> right operand, which is rcx, or the constant iv when imm is set. Does the
// pointer scaling and sets ty. Comparisons leave their result in the flags (vk = 5).
void arith(int op, int lt, int rt, int imm, long iv) {
    int cc = 0x85, k;
    ty = (lt == tLong || rt == tLong) ? tLong : tInt;
    vk = 0;
    if (op == '+' || op == '-') {
        if (lt >= 8 && rt < 8) {
            if (imm) iv = iv * sizeOf(lt - 8);
            else scaleReg(1, sizeOf(lt - 8));
            ty = lt;
        }
        else if (lt < 8 && rt >= 8 && op == '+') { scaleReg(0, sizeOf(rt - 8)); ty = rt; }
        else if (lt >= 8 && rt >= 8 && op == '-') {
            alu("sub");
            movImm(1, sizeOf(lt - 8));
            divide();
            ty = tLong;
            return;
        }
    }
    if (op == '<') cc = 0x8C;
    else if (op == '>') cc = 0x8F;
    else if (op == kLe) cc = 0x8E;
    else if (op == kGe) cc = 0x8D;
    else if (op == kEq) cc = 0x84;
    if (imm && (op == '/' || op == '%')) { movImm(1, iv); imm = 0; }
    if (op == '+' || op == '-' || op == '&' || op == '|' || op == '^') {
        if (imm) aluImm(aluName(op), iv);
        else alu(aluName(op));
    }
    else if (op == '*') {
        k = imm ? log2Exact(iv) : -1;
        if (k > 0) lst("shl rax,%d", k, 0, 0);
        else if (k < 0 && imm) lst("imul rax,rax,%d", iv, 0, 0);
        else if (k < 0) ins("imul rax,rcx");
    }
    else if (op == '/' || op == '%') {
        divide();
        if (op == '%') movRR(0, 2);
    }
    else if (op == kShl || op == kShr) {
        if (imm) lst("%s rax,%d", op == kShl ? "shl" : "sar", iv & 63, 0);
        else lst("%s rax,cl", op == kShl ? "shl" : "sar", 0, 0);
    }
    else {
        if (imm) aluImm("cmp", iv);
        else alu("cmp");
        vk = 5;
        vVal = cc;
        ty = tInt;
    }
}

// the right operand is pending (vk 2-4) and the left one is in rax
void rightOp(int op, int lt, int rt) {
    if (vk == 4) arith(op, lt, rt, 1, vVal);
    else {
        toRcx();
        arith(op, lt, rt, 0, 0);
    }
}

int prec(int t) {
    if (t == kOr) return 1;
    if (t == kAnd) return 2;
    if (t == '|') return 3;
    if (t == '^') return 4;
    if (t == '&') return 5;
    if (t == kEq || t == kNe) return 6;
    if (t == '<' || t == '>' || t == kLe || t == kGe) return 7;
    if (t == kShl || t == kShr) return 8;
    if (t == '+' || t == '-') return 9;
    if (t == '*' || t == '/' || t == '%') return 10;
    return 0;
}

// sign-extend the value in rax according to its type t (only char and int need it)
void signExt(int t) {
    if (t == tChar) ins("movsx rax,al");
    else if (t == tInt) ins("movsxd rax,eax");
}

// System V call: args pushed left to right, popped into registers; rsp is aligned to 16
// around the call by saving the old rsp on the (re-aligned) stack.
void call(int id) {
    int n = 0, rt;
    if (id < 0) fatal("call to undeclared function");
    if (symKind[id] != sFunc) fatal("not a function");
    rt = symType[id];
    next();
    while (tok != ')') {
        assign();
        rv();
        pushR(0);
        n++;
        if (tok == ',') next();
        else break;
    }
    expect(')');
    if (n > 6) fatal("too many arguments");
    while (n > 0) {
        n--;
        popR(argRegs[n]);
    }
    ins("xor eax,eax");               // al = 0 for variadic callees
    pushR(4);
    ins("push qword [rsp]");
    ins("and rsp,-16");
    lst("call _%s", symName[id], 0, 0);
    ins("mov rsp,[rsp+8]");
    signExt(rt);
    ty = rt;
    vk = 0;
}

void primary() {
    int id, n, i;
    if (tok == kNum) {
        vk = 4; vVal = tokVal; ty = tInt;
        next();
    } else if (tok == kStr) {
        flushPush();
        n = newLbl();
        printf("\tlea rax,[L%d]\n\tpostpone { L%d: db ", n, n);
        for (i = 0; i < tokLen; i++) printf("%d,", strBuf[i]);
        printf("0 }\n");
        ty = tChar + 8; vk = 0;
        next();
    } else if (tok == kSizeof) {
        next();
        expect('(');
        n = sizeOf(stars(baseType()));
        expect(')');
        vk = 4; vVal = n; ty = tLong;
    } else if (tok == kId) {
        id = lookup(tokName);
        next();
        if (tok == '(') call(id);
        else if (id < 0) fatal("undefined identifier");
        else if (symKind[id] == sEnum) {
            vk = 4; vVal = symVal[id]; ty = tInt;
        } else if (symKind[id] == sFunc) fatal("function used as a value");
        else {
            vk = symKind[id] == sLocal ? 2 : 3;
            vVal = vk == 2 ? symVal[id] : id;
            ty = symType[id];
            if (symArr[id]) {                 // an array is its own address
                toAddr();
                vk = 0;
                ty += 8;
            }
        }
    } else fatal("syntax error");
}

// ++/-- on an lvalue; post=1 leaves the old value in rax
void incDec(int op, int post) {
    int t = ty, k = vk, d = 1;
    long off = vVal;
    if (!isLval()) fatal("lvalue required");
    if (t >= 8) d = sizeOf(t - 8);
    if (op == kDec) d = -d;
    if (k == 1) {
        movRR(2, 0);
        load(t);
        if (post) pushR(0);
        aluImm("add", d);
        store(t);
        if (post) popR(0);
    } else {
        varLoad(t, k, off, 0);
        if (post) movRR(1, 0);
        aluImm("add", d);
        varStore(t, k, off);
        if (post) movRR(0, 1);
    }
    vk = 0;
    ty = t;
}

void postfixOps() {
    int t, sz;
    while (1) {
        if (tok == '[') {
            next();
            rv();
            t = ty;
            if (t < 8) fatal("subscript of non-pointer");
            sz = sizeOf(t - 8);
            pushLater();
            expr();
            if (owed && vk == 4) {                            // constant index
                owed = 0;
                if (vVal != 0) aluImm("add", vVal * sz);
            } else {
                if (owed && (vk >= 2) && (vk <= 3)) {
                    owed = 0;                                 // simple index: no need to save rax
                    toRcx();
                } else {
                    rv();
                    movRR(1, 0);
                    popR(0);
                }
                lst("lea rax,[rax+rcx*%d]", sz, 0, 0);
            }
            expect(']');
            ty = t - 8;
            vk = 1;
        } else if (tok == kInc || tok == kDec) {
            t = tok;
            next();
            incDec(t, 1);
        } else break;
    }
}

void unary() {
    int t;
    if (tok == '-' || tok == '!' || tok == '~') {
        t = tok;
        next();
        unary();
        if (t == '!') {
            if (vk == 4) vVal = vVal == 0;
            else if (vk == 5) vVal = vVal ^ 1;
            else {
                rv();
                cmp0();
                vk = 5;
                vVal = 0x84;
            }
            ty = tInt;
        } else if (vk == 4) vVal = t == '-' ? -vVal : ~vVal;
        else {
            rv();
            ins(t == '-' ? "neg rax" : "not rax");
        }
    } else if (tok == '*') {
        next();
        unary();
        rv();
        if (ty < 8) fatal("dereference of non-pointer");
        ty -= 8;
        vk = 1;
    } else if (tok == '&') {
        next();
        unary();
        if (!isLval()) fatal("cannot take address");
        toAddr();
        vk = 0;
        ty += 8;
    } else if (tok == kInc || tok == kDec) {
        t = tok;
        next();
        unary();
        incDec(t, 0);
    } else if (tok == '(') {
        next();
        if (isType(tok)) {
            t = stars(baseType());
            expect(')');
            unary();
            rv();
            signExt(t);
            ty = t;
        } else {
            expr();
            expect(')');
            postfixOps();
        }
    } else {
        primary();
        postfixOps();
    }
}

void binary(int minPrec) {
    int op, p, lt, rt, lk, rk, l;
    long lc, rc;
    unary();
    while (prec(tok) >= minPrec) {
        op = tok;
        p = prec(op);
        next();
        if (op == kAnd || op == kOr) {
            // short circuit: if the jump is taken the flags already say "false" (&&) / "true" (||)
            rv();
            l = newLbl();
            cmp0();
            jcc(op == kAnd ? 0x84 : 0x85, l);
            binary(p + 1);
            rv();
            cmp0();
            lbl(l);
            vk = 5; vVal = 0x85; ty = tInt;
        } else {
            lt = ty; lk = vk; lc = vVal;
            if (lk >= 2 && lk <= 4) {
                // the left operand is pending (no code yet), so evaluate the right one first
                binary(p + 1);
                rt = ty; rk = vk; rc = vVal;
                if (lk == 4 && rk == 4 && lt < 8 && rt < 8 && fold(op, lc, rc)) {
                    ty = (lt == tLong || rt == tLong) ? tLong : tInt;
                    continue;
                }
                if (rk < 2 || rk > 4) {
                    rv();
                    movRR(1, 0);                              // rcx = right
                }
                vk = lk; vVal = lc; ty = lt;
                rv();                                         // rax = left
                vk = rk; vVal = rc; ty = rt;
                if (rk < 2 || rk > 4) arith(op, lt, rt, 0, 0);
                else rightOp(op, lt, rt);
            } else {
                rv();
                pushLater();
                binary(p + 1);
                rt = ty;
                if (owed && vk >= 2 && vk <= 4) {
                    owed = 0;                                 // simple right operand: no need to save rax
                    rightOp(op, lt, rt);
                } else {
                    rv();
                    movRR(1, 0);
                    popR(0);
                    arith(op, lt, rt, 0, 0);
                }
            }
        }
    }
}

void assign() {
    int op, t, k, l1, l2, rt;
    long off;
    binary(1);
    if (tok == '?') {
        next();
        l1 = newLbl();
        l2 = newLbl();
        jz(l1);
        assign();
        rv();
        jump(l2);
        lbl(l1);
        expect(':');
        assign();
        rv();
        lbl(l2);
    } else if (tok == '=' || tok == kAddEq || tok == kSubEq) {
        op = tok;
        t = ty; k = vk; off = vVal;
        if (!isLval()) fatal("lvalue required");
        next();
        if (k == 1) {                                         // address in rax: keep it on the stack
            pushR(0);
            if (op != '=') {
                load(t);
                pushR(0);
            }
            assign();
            rv();
            if (op != '=') {
                movRR(1, 0);
                popR(0);
                arith(op == kAddEq ? '+' : '-', t, ty, 0, 0);
            }
            popR(2);
            store(t);
        } else {                                              // a variable: store to it directly
            assign();
            if (op == '=') rv();
            else {
                rt = ty;
                if (vk == 4) {
                    varLoad(t, k, off, 0);
                    arith(op == kAddEq ? '+' : '-', t, rt, 1, vVal);
                } else {
                    rv();
                    movRR(1, 0);
                    varLoad(t, k, off, 0);
                    arith(op == kAddEq ? '+' : '-', t, rt, 0, 0);
                }
            }
            varStore(t, k, off);
        }
        ty = t;
        vk = 0;
    }
}

void expr() { assign(); }

// ---------------------------------------------------------------- statements

void condJump(int target) {
    expect('(');
    expr();
    expect(')');
    jz(target);
}

void localDecl() {
    int bt = baseType(), t, id, n, sz;
    while (1) {
        t = stars(bt);
        if (tok != kId) fatal("variable name expected");
        id = addSym(tokName, sLocal, t, 0);
        next();
        sz = 8;
        if (tok == '[') {
            next();
            n = tokVal;
            expect(kNum);
            expect(']');
            symArr[id] = 1;
            sz = (n * sizeOf(t) + 7) & ~7;
        }
        locOff += sz;
        symVal[id] = -locOff;
        printf("l_%s_%d = %d\n", symName[id], locOff, -locOff);
        if (tok == '=') {
            if (symArr[id]) fatal("array initialiser not supported");
            next();
            assign();
            rv();
            varStore(t, 2, symVal[id]);
        }
        if (tok == ',') next();
        else break;
    }
    expect(';');
}

void compound() {
    int save = nsym;
    expect('{');
    while (tok != '}') {
        if (tok == kEof) fatal("unexpected end of file");
        stmt();
    }
    next();
    nsym = save;
}

void stmt() {
    int l1, l2, l3, l4, oldBrk, oldCont, save;
    if (tok == '{') compound();
    else if (isType(tok)) localDecl();
    else if (tok == ';') next();
    else if (tok == kIf) {
        next();
        l1 = newLbl();
        condJump(l1);
        stmt();
        if (tok == kElse) {
            next();
            l2 = newLbl();
            jump(l2);
            lbl(l1);
            stmt();
            lbl(l2);
        } else lbl(l1);
    } else if (tok == kWhile || tok == kFor) {
        save = nsym;
        l1 = newLbl(); l2 = newLbl(); l3 = newLbl(); l4 = newLbl();
        oldBrk = brkLbl; oldCont = contLbl;
        if (tok == kWhile) {
            next();
            lbl(l1);
            condJump(l2);
            brkLbl = l2; contLbl = l1;
            stmt();
            jump(l1);
        } else {
            // layout: init; l1: cond; jz l2; jmp l4; l3: step; jmp l1; l4: body; jmp l3; l2:
            next();
            expect('(');
            if (isType(tok)) localDecl();
            else { expr(); expect(';'); }
            lbl(l1);
            expr();
            jz(l2);
            expect(';');
            jump(l4);
            lbl(l3);
            expr();
            expect(')');
            jump(l1);
            lbl(l4);
            brkLbl = l2; contLbl = l3;
            stmt();
            jump(l3);
        }
        lbl(l2);
        brkLbl = oldBrk; contLbl = oldCont;
        nsym = save;
    } else if (tok == kReturn) {
        next();
        if (tok != ';') { expr(); rv(); }
        expect(';');
        leaveRet();
    } else if (tok == kBreak || tok == kContinue) {
        l1 = tok == kBreak ? brkLbl : contLbl;
        if (l1 == 0) fatal("break/continue outside a loop");
        next();
        expect(';');
        jump(l1);
    } else {
        expr();
        expect(';');
    }
}

// ---------------------------------------------------------------- top level

void enumDecl() {
    int v = 0, id;
    next();
    expect('{');
    while (tok != '}') {
        if (tok != kId) fatal("enumerator expected");
        id = addSym(tokName, sEnum, tInt, 0);
        next();
        if (tok == '=') {
            next();
            v = tokVal;
            expect(kNum);
        }
        symVal[id] = v++;
        if (tok == ',') next();
    }
    next();
    expect(';');
}

// parses the parameter list after the name; emits a function if a body follows
void funcDecl(char *nm, int rt) {
    int id = lookup(nm), save, n = 0, t, i, pid, fl;
    if (id < 0 || symKind[id] != sFunc) id = addSym(nm, sFunc, rt, 0);
    save = nsym;
    locOff = 0;
    next();
    while (tok != ')') {
        if (tok == kEllipsis) { next(); break; }
        t = stars(baseType());
        if (tok == kId) { pid = addSym(tokName, sLocal, t, 0); next(); }
        else pid = addSym("", sLocal, t, 0);
        if (tok == '[') { next(); expect(']'); symType[pid] += 8; }
        locOff += 8;
        symVal[pid] = -locOff;
        n++;
        if (tok == ',') next();
    }
    expect(')');
    if (n > 6) fatal("too many parameters");
    if (tok == ';') {
        next();
        nsym = save;
        return;
    }
    fl = newLbl();
    printf("\nif used _%s\n_%s:\n", nm, nm);
    pushR(5);
    movRR(5, 4);
    lst("sub rsp,L%d", fl, 0, 0);
    for (i = 0; i < n; i++) {           // name the register parameters and spill them to the stack
        if (symName[save + i][0]) printf("l_%s_%d = %d\n", symName[save + i], 8 * (i + 1), -8 * (i + 1));
        printf("\tmov qword ");
        printMem(2, -8 * (i + 1));
        printf(",%s\n", rn(argRegs[i]));
    }
    compound();
    ins("xor eax,eax");                 // falling off the end returns 0
    leaveRet();
    printf("L%d = %d\nend if\n", fl, (locOff + 15) & ~15);
    nsym = save;
}

void topLevel() {
    int bt, t, id, n;
    char nm[64];
    if (tok == kEnum) { enumDecl(); return; }
    bt = baseType();
    while (1) {
        t = stars(bt);
        if (tok != kId) fatal("name expected");
        strcpy(nm, tokName);
        next();
        if (tok == '(') { funcDecl(nm, t); return; }
        n = 0;
        if (tok == '[') {
            next();
            n = tokVal;
            expect(kNum);
            expect(']');
        }
        id = addSym(nm, sGlobal, t, (n > 0 ? n : 1) * sizeOf(t));
        symArr[id] = n > 0;
        if (tok == ',') next();
        else break;
    }
    expect(';');
}

// compile one source file; functions and globals stay known to later files
void compileFile(char *path) {
    src = readFile(path);
    line = 1;
    next();
    while (tok != kEof) topLevel();
}

// Output goes to stdout: FASM source for a standalone Linux x86-64 executable. The runtime (top of
// this file, in the same language) is compiled first, so no libc is needed.
int main(int argc, char **argv) {
    char rtPath[256];
    int i, n;
    if (argc < 2) {
        dprintf(2, "usage: mcc file.c > file.asm && fasm file.asm file\n");
        return 1;
    }
    strcpy(rtPath, argv[0]);
    n = strlen(rtPath);
    while (n > 0 && rtPath[n - 1] != '/') n--;
    strcpy(rtPath + n, "mcc.c");
    initSyms();
    addSym("syscall", sFunc, tLong, 0);
    printf("format ELF64 executable 3\nentry start\nsegment readable executable\n");
    printf("start:\n\tmov rdi,[rsp]\n\tlea rsi,[rsp+8]\n\tcall _main\n\tmov rdi,rax\n\tcall _exit\n");
    // syscall(n, a, b, c) is the only code not written in C
    printf("if used _syscall\n_syscall:\n\tmov rax,rdi\n\tmov rdi,rsi\n\tmov rsi,rdx\n\tmov rdx,rcx\n\tsyscall\n\tret\nend if\n");
    rtOnly = 1;
    compileFile(rtPath);
    rtOnly = 0;
    compileFile(argv[1]);
    printf("postpone { segment readable writeable }\n");
    for (i = 0; i < nsym; i++)
        if (symKind[i] == sGlobal) printf("postpone { align 8\n_%s rb %d }\n", symName[i], symVal[i]);
    return 0;
}
