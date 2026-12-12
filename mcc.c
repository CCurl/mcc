// mcc.c - a tiny self-hosting C-subset compiler. See README.md for the supported subset.
// Bootstrap:  gcc -w -o mcc0 mcc.c   (mcc0 uses libc; the programs it compiles use the runtime below)
//             ./mcc0 -o mcc1 mcc.c
// Use:        ./mcc -o prog prog.c
//
// The runtime below (Linux x86-64, no libc) is only seen by mcc, never by gcc. mcc compiles
// this region of its own source file (found next to the executable) in front of every program;
// when the program is mcc.c itself the region is skipped, since it is already there.
// There are no va_lists, so printf accepts at most 5 arguments after the format, dprintf and
// sprintf at most 4 (they arrive in registers). The only non-C code is the syscall stub made by main().
#ifdef __MCC__
long syscall(long n, long a, long b, long c);

char outBuf[65536];
int outLen;
long heapEnd;
char *sinkPtr;

long write(int fd, char *buf, long n) { return syscall(1, fd, buf, n); }
long read(int fd, char *buf, long n) { return syscall(0, fd, buf, n); }
int open(char *path, int flags, int mode) { return syscall(2, path, flags, mode); }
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

// stdout is buffered (flushed by exit); fd -1 appends to the string at sinkPtr (for sprintf);
// other fds are written byte by byte
void putCh(int fd, int c) {
    char ch = c;
    if (fd == -1) { *sinkPtr++ = c; return; }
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

void putHex(int fd, long v) {
    char tmp[24];
    int n = 0;
    if (v == 0) putCh(fd, '0');
    while (v > 0) { tmp[n++] = "0123456789abcdef"[v % 16]; v = v / 16; }
    while (n > 0) putCh(fd, tmp[--n]);
}

// supports %d (also %ld), %x, %s, %c and %%
void vfmt(int fd, char *f, long *args) {
    int n = 0;
    char *s;
    while (*f) {
        if (*f != '%') { putCh(fd, *f++); continue; }
        f++;
        if (*f == 'l') f++;
        if (*f == 'd') putNum(fd, args[n++]);
        else if (*f == 'x') putHex(fd, args[n++]);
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

int sprintf(char *buf, char *fmt, long a, long b, long c, long d) {
    long args[4];
    args[0] = a; args[1] = b; args[2] = c; args[3] = d;
    sinkPtr = buf;
    vfmt(-1, fmt, args);
    *sinkPtr = 0;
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
    int fd = open(name, 0, 0);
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
    argRegs[0] = 7; argRegs[1] = 6; argRegs[2] = 2;     // rdi rsi rdx rcx r8 r9
    argRegs[3] = 1; argRegs[4] = 8; argRegs[5] = 9;
    regName[0] = "rax"; regName[1] = "rcx"; regName[2] = "rdx"; regName[3] = "rbx";
    regName[4] = "rsp"; regName[5] = "rbp"; regName[6] = "rsi"; regName[7] = "rdi";
    regName[8] = "r8";  regName[9] = "r9";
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

// ---------------------------------------------------------------- types & emit helpers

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

// ---------------------------------------------------------------- x86-64 encoder
// Registers: 0 rax, 1 rcx, 2 rdx, 4 rsp, 5 rbp, 6 rsi, 7 rdi, 8 r8, 9 r9. Code is appended to
// code[]; jumps and calls use 32-bit displacements that are patched once everything is known.

void b1(int x) {
    if (codeLen >= 1000000) fatal("program too large");
    code[codeLen++] = x;
}
void b2(int a, int b) { b1(a); b1(b); }
void b3(int a, int b, int c) { b1(a); b1(b); b1(c); }
void b4(int a, int b, int c, int d) { b1(a); b1(b); b1(c); b1(d); }
void d32(int x) { b4(x, x >> 8, x >> 16, x >> 24); }
void put32(int at, int x) {
    code[at] = x; code[at + 1] = x >> 8; code[at + 2] = x >> 16; code[at + 3] = x >> 24;
}

// ---- listing: with -S every instruction is also printed as Intel-syntax text ----

char *rn(int r) { return regName[r]; }
char *sizeName(int s) { return s == 1 ? "byte" : s == 4 ? "dword" : "qword"; }
char *loadOp(int s) { return s == 1 ? "movsx" : s == 4 ? "movsxd" : "mov"; }

char *opName(int ext) {                          // ALU operation selected by a ModRM /digit
    if (ext == 0) return "add";
    if (ext == 1) return "or";
    if (ext == 4) return "and";
    if (ext == 5) return "sub";
    if (ext == 6) return "xor";
    return "cmp";
}

char *ccName(int cc) {                           // condition named by a jcc opcode
    if (cc == 0x84) return "e";
    if (cc == 0x8C) return "l";
    if (cc == 0x8D) return "ge";
    if (cc == 0x8E) return "le";
    if (cc == 0x8F) return "g";
    return "ne";
}

// Output lines are held back by one, so that a push that turns out to be unnecessary can still
// be dropped (lstDrop) before it is printed.
void lstOut(char *pre, char *fmt, long a, long b, long c, long d) {
    if (!listing) return;
    if (hasPend) printf("%s", pendBuf);
    sprintf(lnBuf, fmt, a, b, c, d);
    sprintf(pendBuf, "%s%s\n", pre, lnBuf);
    hasPend = 1;
}
void lstFlush() {
    if (hasPend) printf("%s", pendBuf);
    hasPend = 0;
}
void lstDrop() { hasPend = 0; }
void lst(char *fmt, long a, long b, long c) { lstOut("\t", fmt, a, b, c, 0); }
void ins(char *s) { lstOut("\t", s, 0, 0, 0, 0); }

// "[rbp-16]" for a local (offsets are negative) or "[0x600010]" for a global
char *memText(int k, long off) {
    if (k == 2) sprintf(memBuf, "[rbp%d]", off, 0, 0, 0);
    else sprintf(memBuf, "[0x%x]", off, 0, 0, 0);
    return memBuf;
}

// a comment with the text of the string literal just compiled
void lstStr() {
    int i, c, n = 0;
    char s[96];
    if (!listing) return;
    for (i = 0; i < tokLen && i < 40; i++) {
        c = strBuf[i];
        if (c == 10) { s[n++] = '\\'; s[n++] = 'n'; }
        else s[n++] = c >= 32 && c < 127 ? c : '.';
    }
    s[n] = 0;
    lstOut("\t\t", "; \"%s\"", s, 0, 0, 0);
}

int newLbl() {
    if (labelCnt >= 100000) fatal("too many labels");
    return ++labelCnt;
}
void lbl(int n) {
    lblPos[n] = codeLen;
    lstOut("", ".L%d:", n, 0, 0, 0);
}

// 32-bit placeholder: tgt > 0 is a function symbol, tgt < 0 is minus a label number
void fixup(int tgt) {
    if (nfix >= 100000) fatal("too many jumps and calls");
    fixSite[nfix] = codeLen;
    fixTgt[nfix++] = tgt;
    d32(0);
}

void jump(int n) { lst("jmp .L%d", n, 0, 0); b1(0xE9); fixup(-n); }
void jcc(int cc, int n) { lst("j%s .L%d", ccName(cc), n, 0); b2(0x0F, cc); fixup(-n); }
void cmp0() { ins("cmp rax,0"); b4(0x48, 0x83, 0xF8, 0x00); }

void movRR(int dst, int src) {
    lst("mov %s,%s", rn(dst), rn(src), 0);
    b3(0x48 | (src >> 3) << 2 | (dst >> 3), 0x89, 0xC0 | (src & 7) << 3 | (dst & 7));
}
void movImm(int r, int v) {
    lst(v >= 65536 ? "mov %s,0x%x" : "mov %s,%d", rn(r), v, 0);      // addresses read better in hex
    b3(0x48 | (r >> 3), 0xC7, 0xC0 | (r & 7));
    d32(v);
}
void leaLocal(int r, int off) {
    lst("lea %s,[rbp%d]", rn(r), off, 0);
    b3(0x48 | (r >> 3) << 2, 0x8D, 0x85 | (r & 7) << 3);
    d32(off);
}
void pushR(int r) { lst("push %s", rn(r), 0, 0); if (r >= 8) b1(0x41); b1(0x50 + (r & 7)); }
void popR(int r) { lst("pop %s", rn(r), 0, 0); if (r >= 8) b1(0x41); b1(0x58 + (r & 7)); }
void alu(int opc) {                          // rax = rax <op> rcx; 01 add, 29 sub, 21 and, 09 or, 31 xor, 39 cmp
    lst("%s rax,rcx", opName(opc >> 3), 0, 0);
    b3(0x48, opc, 0xC8);
}
void setcc(int cc) {                         // al = flag, zero-extended into rax
    lst("set%s al", ccName(cc - 16), 0, 0);
    ins("movzx rax,al");
    b3(0x0F, cc, 0xC0);
    b4(0x48, 0x0F, 0xB6, 0xC0);
}
void scaleReg(int r, int sz) {
    if (sz > 1) {
        lst("imul %s,%s,%d", rn(r), rn(r), sz);
        b3(0x48, 0x69, 0xC0 | (r & 7) << 3 | (r & 7));
        d32(sz);
    }
}
void leaveRet() { ins("leave"); ins("ret"); b2(0xC9, 0xC3); }

// load/store go through [rax] / [rdx] according to the size of type t
void load(int t) {
    int s = sizeOf(t);
    lst("%s rax,%s [rax]", loadOp(s), sizeName(s), 0);
    if (s == 1) b4(0x48, 0x0F, 0xBE, 0x00);       // movsx rax,byte [rax]
    else if (s == 4) b3(0x48, 0x63, 0x00);        // movsxd rax,dword [rax]
    else b3(0x48, 0x8B, 0x00);                    // mov rax,[rax]
}

void store(int t) {
    int s = sizeOf(t);
    lst("mov %s [rdx],%s", sizeName(s), s == 1 ? "al" : s == 4 ? "eax" : "rax", 0);
    if (s == 1) b2(0x88, 0x02);                   // mov [rdx],al
    else if (s == 4) b2(0x89, 0x02);              // mov [rdx],eax
    else b3(0x48, 0x89, 0x02);                    // mov [rdx],rax
}

// ---- operand states ----
// The value of the expression just parsed is described by vk (and vVal, ty):
//   0  in rax
//   1  an lvalue whose address is in rax
//   2  an lvalue: the local variable at [rbp+vVal]
//   3  an lvalue: the global variable at [vVal] (absolute address)
//   4  the constant vVal
//   5  in the flags; vVal is the jcc opcode that is taken when the value is true
// States 2-5 have emitted no code yet, so simple operands cost no registers and no push/pop,
// constants fold, and comparisons feed conditional jumps directly. rv() puts the value in rax.

int isLval() { return vk >= 1 && vk <= 3; }

// memory operand [rbp+off] (k = 2) or [off] (k = 3) with ModRM reg field r
void memRef(int k, int r, long off) {
    if (k == 3) { b2(0x04 | r << 3, 0x25); d32(off); }
    else if (off >= -128 && off <= 127) { b1(0x45 | r << 3); b1(off); }
    else { b1(0x85 | r << 3); d32(off); }
}

// register r (0 rax, 1 rcx) = variable of type t
void varLoad(int t, int k, long off, int r) {
    int s = sizeOf(t);
    if (listing) lstOut("\t", "%s %s,%s %s", loadOp(s), rn(r), sizeName(s), memText(k, off));
    if (s == 1) b3(0x48, 0x0F, 0xBE);          // movsx r,byte
    else if (s == 4) b2(0x48, 0x63);           // movsxd r,dword
    else b2(0x48, 0x8B);                       // mov r,qword
    memRef(k, r, off);
}

// variable of type t = rax
void varStore(int t, int k, long off) {
    int s = sizeOf(t);
    if (listing) lstOut("\t", "mov %s %s,%s", sizeName(s), memText(k, off), s == 1 ? "al" : s == 4 ? "eax" : "rax", 0);
    if (s == 1) b1(0x88);                      // mov byte,al
    else if (s == 4) b1(0x89);                 // mov dword,eax
    else b2(0x48, 0x89);                       // mov qword,rax
    memRef(k, 0, off);
}

// rax = rax <op> v; ext: 0 add, 1 or, 4 and, 5 sub, 6 xor, 7 cmp
void aluImm(int ext, long v) {
    lst("%s rax,%d", opName(ext), v, 0);
    if (v >= -128 && v <= 127) { b3(0x48, 0x83, 0xC0 | ext << 3); b1(v); }
    else { b3(0x48, 0x81, 0xC0 | ext << 3); d32(v); }
}

// load a pending variable or constant (vk 2-4) into rcx
void toRcx() {
    if (vk == 4) movImm(1, vVal);
    else varLoad(ty, vk, vVal, 1);
    vk = 0;
}

// make the address of a pending variable available in rax
void toAddr() {
    if (vk == 2) leaLocal(0, vVal);
    else if (vk == 3) movImm(0, vVal);
    vk = 1;
}

// put the value of the pending expression in rax
void rv() {
    if (vk == 1) load(ty);
    else if (vk == 2 || vk == 3) varLoad(ty, vk, vVal, 0);
    else if (vk == 4) movImm(0, vVal);
    else if (vk == 5) { setcc(vVal + 16); ty = tInt; }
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

// rax = rax <op> right operand, which is rcx, or the constant iv when imm is set. Does the
// pointer scaling and sets ty. Comparisons leave their result in the flags (vk = 5).
void divide() {
    ins("cqo");
    ins("idiv rcx");
    b2(0x48, 0x99);
    b3(0x48, 0xF7, 0xF9);
}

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
            alu(0x29);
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
    if (op == '+') { if (imm) aluImm(0, iv); else alu(0x01); }
    else if (op == '-') { if (imm) aluImm(5, iv); else alu(0x29); }
    else if (op == '&') { if (imm) aluImm(4, iv); else alu(0x21); }
    else if (op == '|') { if (imm) aluImm(1, iv); else alu(0x09); }
    else if (op == '^') { if (imm) aluImm(6, iv); else alu(0x31); }
    else if (op == '*') {
        k = imm ? log2Exact(iv) : -1;
        if (k > 0) { lst("shl rax,%d", k, 0, 0); b4(0x48, 0xC1, 0xE0, k); }
        else if (k < 0 && imm) { lst("imul rax,rax,%d", iv, 0, 0); b3(0x48, 0x69, 0xC0); d32(iv); }
        else if (k < 0) { ins("imul rax,rcx"); b4(0x48, 0x0F, 0xAF, 0xC1); }
    }
    else if (op == '/' || op == '%') {
        divide();
        if (op == '%') movRR(0, 2);
    }
    else if (op == kShl || op == kShr) {
        k = op == kShl ? 0xE0 : 0xF8;
        if (imm) { lst("%s rax,%d", k == 0xE0 ? "shl" : "sar", iv & 63, 0); b4(0x48, 0xC1, k, iv & 63); }
        else { lst("%s rax,cl", k == 0xE0 ? "shl" : "sar", 0, 0); b3(0x48, 0xD3, k); }
    }
    else {
        if (imm) aluImm(7, iv);
        else alu(0x39);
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
    if (t == tChar) { ins("movsx rax,al"); b4(0x48, 0x0F, 0xBE, 0xC0); }
    else if (t == tInt) { ins("movsxd rax,eax"); b3(0x48, 0x63, 0xC0); }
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
    b2(0x31, 0xC0);
    pushR(4);
    ins("push qword [rsp]");
    b3(0xFF, 0x34, 0x24);
    ins("and rsp,-16");
    b4(0x48, 0x83, 0xE4, 0xF0);
    lst("call %s", symName[id], 0, 0);
    b1(0xE8);
    fixup(id);
    ins("mov rsp,[rsp+8]");
    b4(0x48, 0x8B, 0x64, 0x24);
    b1(8);
    signExt(rt);
    ty = rt;
    vk = 0;
}

// String literals live in strData[] (mapped at 0x500000), globals in a zeroed segment at 0x600000.
void primary() {
    int id, n, i;
    if (tok == kNum) {
        vk = 4; vVal = tokVal; ty = tInt;
        next();
    } else if (tok == kStr) {
        if (strLen + tokLen + 1 > 262144) fatal("too many string literals");
        n = strLen;
        for (i = 0; i < tokLen; i++) strData[strLen++] = strBuf[i];
        strData[strLen++] = 0;
        movImm(0, 0x500000 + n);
        lstStr();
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
            vVal = symVal[id];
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
        aluImm(0, d);
        store(t);
        if (post) popR(0);
    } else {
        varLoad(t, k, off, 0);
        if (post) movRR(1, 0);
        aluImm(0, d);
        varStore(t, k, off);
        if (post) movRR(0, 1);
    }
    vk = 0;
    ty = t;
}

void postfixOps() {
    int t, sz, pushPos, sc;
    while (1) {
        if (tok == '[') {
            next();
            rv();
            t = ty;
            if (t < 8) fatal("subscript of non-pointer");
            sz = sizeOf(t - 8);
            pushPos = codeLen;
            pushR(0);
            expr();
            if (vk == 4 && codeLen == pushPos + 1) {          // constant index
                codeLen = pushPos;
                lstDrop();
                if (vVal != 0) aluImm(0, vVal * sz);
            } else {
                if (vk >= 2 && vk <= 3 && codeLen == pushPos + 1) {
                    codeLen = pushPos;                        // simple index: no need to save rax
                    lstDrop();
                    toRcx();
                } else {
                    rv();
                    movRR(1, 0);
                    popR(0);
                }
                sc = sz == 8 ? 3 : sz == 4 ? 2 : sz == 2 ? 1 : 0;
                lst("lea rax,[rax+rcx*%d]", sz, 0, 0);
                b3(0x48, 0x8D, 0x04);
                b1(sc << 6 | 8);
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
            if (t == '-') { ins("neg rax"); b3(0x48, 0xF7, 0xD8); }
            else { ins("not rax"); b3(0x48, 0xF7, 0xD0); }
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
    int op, p, lt, rt, lk, rk, l, pushPos;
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
                pushPos = codeLen;
                pushR(0);
                binary(p + 1);
                rt = ty;
                if (vk >= 2 && vk <= 4 && codeLen == pushPos + 1) {
                    codeLen = pushPos;                        // simple right operand: no need to save rax
                    lstDrop();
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
    int id = lookup(nm), save, n = 0, t, i, pid, fl, fno;
    if (id < 0 || symKind[id] != sFunc) id = addSym(nm, sFunc, rt, -1);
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
    symVal[id] = codeLen;
    fno = newLbl();
    lstOut("", "", 0, 0, 0, 0);
    lstOut("", "%s:", nm, 0, 0, 0);
    pushR(5);
    movRR(5, 4);
    lst("sub rsp,F%d", fno, 0, 0);
    b3(0x48, 0x81, 0xEC);               // the frame size is patched in below
    fl = codeLen;
    d32(0);
    for (i = 0; i < n; i++) {           // spill register parameters to their stack slots
        lst("mov [rbp-%d],%s", 8 * (i + 1), rn(argRegs[i]), 0);
        b3(0x48 | (argRegs[i] >> 3) << 2, 0x89, 0x45 | (argRegs[i] & 7) << 3);
        b1(-8 * (i + 1));
    }
    compound();
    ins("xor eax,eax");                 // falling off the end returns 0
    b2(0x31, 0xC0);
    leaveRet();
    lstOut("", "F%d = %d", fno, (locOff + 15) & ~15, 0, 0);
    put32(fl, (locOff + 15) & ~15);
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
        id = addSym(nm, sGlobal, t, 0x600000 + bssLen);
        symArr[id] = n > 0;
        bssLen = (bssLen + (n > 0 ? n : 1) * sizeOf(t) + 7) & ~7;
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

// little-endian store of n bytes into the ELF header buffer
void putLE(int at, long v, int n) {
    int i;
    for (i = 0; i < n; i++) {
        hdr[at + i] = v;
        v = v >> 8;
    }
}

void phdr(int at, int flags, long off, long vaddr, long size, long memSize) {
    putLE(at, 1, 4);               // PT_LOAD
    putLE(at + 4, flags, 4);
    putLE(at + 8, off, 8);
    putLE(at + 16, vaddr, 8);
    putLE(at + 24, vaddr, 8);
    putLE(at + 32, size, 8);
    putLE(at + 40, memSize, 8);
    putLE(at + 48, 4096, 8);
}

// Layout: [ELF header + 3 program headers][code] at 0x400000 (r-x), string data at 0x500000 (r--,
// page-aligned in the file), globals at 0x600000 (rw-, zero-filled, not stored in the file).
void writeElf(char *outPath) {
    int i, entry, tgt, pos, fd, strOff;
    entry = codeLen;                    // _start: main(argc, argv), then exit(result)
    if (lookup("main") < 0 || lookup("exit") < 0) fatal("main or exit is not defined");
    b4(0x48, 0x8B, 0x3C, 0x24);         // mov rdi,[rsp]
    b4(0x48, 0x8D, 0x74, 0x24);         // lea rsi,[rsp+8]
    b1(8);
    b1(0xE8);
    fixup(lookup("main"));
    movRR(7, 0);
    b1(0xE8);
    fixup(lookup("exit"));
    for (i = 0; i < nfix; i++) {
        tgt = fixTgt[i];
        if (tgt < 0) pos = lblPos[-tgt];
        else pos = symVal[tgt];
        if (pos < 0) fatal("function declared but never defined");
        put32(fixSite[i], pos - (fixSite[i] + 4));
    }
    strOff = (232 + codeLen + 4095) & ~4095;
    hdr[0] = 0x7F; hdr[1] = 'E'; hdr[2] = 'L'; hdr[3] = 'F';
    hdr[4] = 2; hdr[5] = 1; hdr[6] = 1;             // 64-bit, little endian, version 1
    putLE(16, 2, 2);                                // ET_EXEC
    putLE(18, 0x3E, 2);                             // x86-64
    putLE(20, 1, 4);
    putLE(24, 0x400000 + 232 + entry, 8);
    putLE(32, 64, 8);                               // program headers follow the ELF header
    putLE(52, 64, 2);
    putLE(54, 56, 2);
    putLE(56, 3, 2);
    putLE(58, 64, 2);
    phdr(64, 5, 0, 0x400000, 232 + codeLen, 232 + codeLen);
    phdr(120, 4, strOff, 0x500000, strLen, strLen);
    phdr(176, 6, 0, 0x600000, 0, bssLen);
    fd = open(outPath, 577, 493);                   // O_WRONLY|O_CREAT|O_TRUNC, mode 0755
    if (fd < 0) fatal("cannot create output file");
    write(fd, hdr, 232);
    write(fd, code, codeLen);
    write(fd, zeros, strOff - 232 - codeLen);
    write(fd, strData, strLen);
    close(fd);
}

// Output is a standalone Linux x86-64 executable. The runtime (top of this file, in the same
// language) is compiled first, so no libc is needed.
int main(int argc, char **argv) {
    char rtPath[256];
    char *inPath = 0;
    char *outPath = "a.out";
    int i, n, wantList = 0, firstUser;
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) outPath = argv[++i];
        else if (strcmp(argv[i], "-S") == 0) wantList = 1;
        else inPath = argv[i];
    }
    if (inPath == 0) {
        dprintf(2, "usage: mcc [-S] [-o output] file.c\n");
        return 1;
    }
    strcpy(rtPath, argv[0]);
    n = strlen(rtPath);
    while (n > 0 && rtPath[n - 1] != '/') n--;
    strcpy(rtPath + n, "mcc.c");
    initSyms();
    // syscall(n, a, b, c) is the only code not written in C
    addSym("syscall", sFunc, tLong, codeLen);
    movRR(0, 7); movRR(7, 6); movRR(6, 2); movRR(2, 1);
    b2(0x0F, 0x05);                     // syscall
    b1(0xC3);
    rtOnly = 1;
    compileFile(rtPath);
    rtOnly = 0;
    listing = wantList;                 // -S lists the user's program, not the runtime
    firstUser = nsym;
    compileFile(inPath);
    for (i = firstUser; i < nsym; i++)
        if (symKind[i] == sGlobal) lstOut("", "; global %s at 0x%x", symName[i], symVal[i], 0, 0);
    lstFlush();
    writeElf(outPath);
    return 0;
}
