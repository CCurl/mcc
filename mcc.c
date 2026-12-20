// mcc.c - a tiny self-hosting C-subset compiler. See README.md for the supported subset.
// mcc parses each function into three-address IR (declared in mcc.h), then writes FASM (flat
// assembler) source for a standalone Linux x86-64 executable from that IR.
// Bootstrap:  gcc -Wall -Wextra -fno-builtin -o mcc0 mcc.c   (mcc0 uses libc; the programs it compiles use the runtime below)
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
    if (nsym >= symMax || poolLen + strlen(name) + 1 >= poolMax) fatal("symbol table full");
    strcpy(pool + poolLen, name);
    symName[nsym] = pool + poolLen;
    poolLen += strlen(name) + 1;
    symKind[nsym] = kind;
    symType[nsym] = type;
    symVal[nsym] = val;
    symArr[nsym] = 0;
    symHasInit[nsym] = 0;
    return nsym++;
}

int lookup(char *name) {
    int i;
    for (i = nsym - 1; i >= 0; i--) if (strcmp(symName[i], name) == 0) return i;
    return -1;
}

// drops a scope's symbols but keeps #defines read ahead while it was open
void endScope(int save) {
    int i, j = save;
    for (i = save; i < nsym; i++) if (symKind[i] == sEnum) { symName[j] = symName[i]; symKind[j] = sEnum; symType[j] = symType[i]; symVal[j++] = symVal[i]; }
    nsym = j;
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
    addSym("do", sKw, 0, kDo);
    addSym("return", sKw, 0, kReturn); addSym("break", sKw, 0, kBreak);
    addSym("continue", sKw, 0, kContinue);
    addSym("int", sKw, 0, kInt);       addSym("char", sKw, 0, kChar);
    addSym("long", sKw, 0, kLong);     addSym("void", sKw, 0, kVoid);
    addSym("enum", sKw, 0, kEnum);     addSym("sizeof", sKw, 0, kSizeof);
    addSym("register", sKw, 0, kRegister);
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
    } else if (!rtOnly && strncmp(src, "define ", 7) == 0) {
        src += 7; next();
        if (tok != kId) fatal("#define name expected");
        strcpy(name, tokName);
        next();
        if ((n = tok == '-')) next();
        if (tok != kNum) fatal("#define value must be a number");
        addSym(name, sEnum, tLong, n ? -tokVal : tokVal);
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
    if (c == '<' && src[1] == '<' && src[2] == '=') { src += 3; tok = kShlEq; return; }
    if (c == '>' && src[1] == '>' && src[2] == '=') { src += 3; tok = kShrEq; return; }
    if (two('=', '=', kEq) || two('!', '=', kNe) || two('<', '=', kLe) || two('>', '=', kGe) ||
            two('&', '&', kAnd) || two('|', '|', kOr) || two('<', '<', kShl) || two('>', '>', kShr) ||
            two('+', '+', kInc) || two('-', '-', kDec) || two('+', '=', kAddEq) || two('-', '=', kSubEq) ||
            two('*', '=', kMulEq) || two('/', '=', kDivEq) || two('%', '=', kModEq) ||
            two('&', '=', kAndEq) || two('|', '=', kOrEq) || two('^', '=', kXorEq))
        return;
    tok = c;
    src++;
}

// ---------------------------------------------------------------- types

int sizeOf(int t) {
    if (t >= 8) return 8;
    if (t == tChar) return 1;
    if (t == tLong) return 8;
    return 1;
}

int isType(int t) { return t == kInt || t == kChar || t == kLong || t == kVoid; }

int baseType() {
    int t = 0;
    if (tok == kChar) t = tChar;
    else if (tok == kInt || tok == kLong) t = tLong;
    else if (tok == kVoid) t = tVoid;
    else fatal("type expected");
    next();
    return t;
}

int stars(int t) {
    while (tok == '*') { t += 8; next(); }
    return t;
}

// ---------------------------------------------------------------- IR
// The parser builds the IR for each function (the ops are described in mcc.h). A value is a
// virtual register (vreg). Expressions leave their result in vr: with lv set, vr is the address of
// an lvalue of type ty, otherwise vr holds the value. rvalue() loads an lvalue when a value is needed.

int emit(int op, int dst, long a, long b, int k) {
    if (irN >= irMax) fatal("program too big");
    irOp[irN] = op;
    irDst[irN] = dst;
    irA[irN] = a;
    irB[irN] = b;
    irK[irN] = k;
    return irN++;
}

int newV() { return nvreg++; }
int newLbl() { return ++labelCnt; }

int constV(long v) {
    int d = newV();
    emit(iConst, d, v, 0, 0);
    return d;
}

int binV(int op, int a, int b) {
    int d = newV();
    emit(iBin, d, a, b, op);
    return d;
}

int unV(int op, int a) {
    int d = newV();
    emit(iUn, d, a, 0, op);
    return d;
}

int scaleV(int v, int sz) {
    if (sz > 1) return binV('*', v, constV(sz));
    return v;
}

int isCmp(int op) { return op == '<' || op == '>' || op == kLe || op == kGe || op == kEq || op == kNe; }

// The binary operator behind a compound assignment token (x op= y is x = x op y).
int compoundOp(int t) {
    if (t == kAddEq) return '+';
    if (t == kSubEq) return '-';
    if (t == kMulEq) return '*';
    if (t == kDivEq) return '/';
    if (t == kModEq) return '%';
    if (t == kAndEq) return '&';
    if (t == kOrEq) return '|';
    if (t == kXorEq) return '^';
    if (t == kShlEq) return kShl;
    return kShr;
}

// a <op> b, where a has type lt and b has type rt; sets ty to the type of the result.
// Pointer arithmetic scales the integer operand by the size of the pointed-to type.
int arithV(int op, int a, int lt, int b, int rt) {
    int d;
    ty = tLong;
    if (op == '+' || op == '-') {
        if (lt >= 8 && rt < 8) {
            b = scaleV(b, sizeOf(lt - 8));
            ty = lt;
        } else if (lt < 8 && rt >= 8 && op == '+') {
            a = scaleV(a, sizeOf(rt - 8));
            ty = rt;
        } else if (lt >= 8 && rt >= 8 && op == '-') {
            d = binV('-', a, b);
            ty = tLong;
            return binV('/', d, constV(sizeOf(lt - 8)));
        }
    }
    d = binV(op, a, b);
    if (isCmp(op)) ty = tLong;
    return d;
}

int loadV(int t, int addr) {
    int d = newV();
    emit(iLoad, d, addr, 0, sizeOf(t));
    return d;
}

void storeV(int t, int addr, int v) { emit(iStore, 0, addr, v, sizeOf(t)); }

int addrLocal(long off, int arr) {
    int d = newV();
    emit(iAddrLocal, d, off, 0, arr);   // arr: the local is an array, so its slot cannot be promoted
    return d;
}

int addrGlobal(int id) {
    int d = newV();
    emit(iAddrGlobal, d, id, 0, 0);
    return d;
}

// sign-extends a (of type t) when t is char; other types are already right
int extV(int t, int a) {
    int d;
    if (t != tChar) return a;
    d = newV();
    emit(iSext, d, a, 0, sizeOf(t));
    return d;
}

// the value of the expression just parsed, as a vreg
int rvalue() {
    int v = vr;
    if (lv) v = loadV(ty, vr);
    lv = 0;
    return v;
}

void setVal(int v, int t) { vr = v; ty = t; lv = 0; }
void setLv(int addr, int t) { vr = addr; ty = t; lv = 1; }

void lbl(int n) { emit(iLabel, 0, n, 0, 0); }
void jump(int n) { emit(iJmp, 0, n, 0, 0); }

void jz(int n) {
    int c = rvalue();
    emit(iBz, 0, c, n, 0);
}

void jnz(int n) {
    int c = rvalue();
    emit(iBnz, 0, c, n, 0);
}

// ---------------------------------------------------------------- expressions

// ---------------------------------------------------------------- inlining
// A call to a short function whose body is already complete is replaced by a copy of its IR. The
// copy's vregs, labels and locals are renumbered after the caller's, the arguments are stored into
// the copied parameter slots, and each return moves its value to the result and jumps to the end.

enum { inlineMax = 40 };          // longest function body (in IR ops) that is inlined
int inlVB, inlLF, inlLB, inlOff;  // renumbering of the copy: vreg base, first label, new label base, local base

int inlV(int v) { return v < 0 ? v : v + inlVB; }
int inlL(int l) { return l - inlLF + inlLB; }

// the iFuncEnd index of the function whose iFunc op is s, or 0 if it is too long or has string data
int inlineEnd(int s) {
    int e = s + 1;
    while (irOp[e] != iFuncEnd) {
        if (irOp[e] == iData || e - s > inlineMax) return 0;
        e++;
    }
    return e;
}

// copies the body of function s (ops s+1..e-1) into the caller; av are the argument vregs
int inlineCall(int s, int e, int av[], int n) {
    int d, end, i, j, p, op, base;
    long a, b;     // a constant operand may be wider than int
    if (locOff + irB[s] >= slotsSz * 8) fatal("frame too large");
    inlOff = locOff;
    locOff += irB[s];
    d = newV();
    inlVB = nvreg;
    nvreg += irK[s];
    inlLF = labFirst[s];
    inlLB = labelCnt + 1;
    labelCnt += labLast[s] - labFirst[s] + 1;
    end = newLbl();
    emit(iConst, d, 0, 0, 0);     // the result of a function that returns nothing
    for (i = 0; i < regCnt[s]; i++) slotReg[regPool[regBase[s] + i] + inlOff / 8] = 1;
    for (i = 0; i < n; i++) {
        p = newV();
        emit(iAddrLocal, p, -8 * (i + 1) - inlOff, 0, 0);
        emit(iStore, 0, p, av[i], 8);
    }
    for (i = s + 1; i < e; i++) {
        op = irOp[i];
        if (op == iSpill) continue;
        a = irA[i];
        b = irB[i];
        if (op == iRet) {
            if (a >= 0) emit(iMov, d, inlV(a), 0, 0);
            emit(iJmp, 0, end, 0, 0);
            continue;
        }
        if (op == iCall) {
            if (irArgN + irK[i] > irArgMax) fatal("program too big");
            base = irArgN;
            for (j = 0; j < irK[i]; j++) irArg[irArgN++] = inlV(irArg[b + j]);
            b = base;
        }
        else if (op == iAddrLocal) a -= inlOff;
        else if (op == iLabel || op == iJmp) a = inlL(a);
        else if (op == iBz || op == iBnz) { a = inlV(a); b = inlL(b); }
        else if (op == iStore || op == iBin) { a = inlV(a); b = inlV(b); }
        else if (op == iMov || op == iUn || op == iSext || op == iLoad) a = inlV(a);
        emit(op, writesDst(op) ? inlV(irDst[i]) : 0, a, b, irK[i]);
    }
    emit(iLabel, 0, end, 0, 0);
    return d;
}

// System V call: the arguments are evaluated left to right into vregs, then passed in registers
int call(int id) {
    int av[6], n = 0, rt, base, d, e = 0, i;
    if (id < 0) fatal("call to undeclared function");
    if (symKind[id] != sFunc) fatal("not a function");
    rt = symType[id];
    next();
    while (tok != ')') {
        assign();
        if (n == 6) fatal("too many arguments");
        av[n++] = rvalue();
        if (tok == ',') next();
        else break;
    }
    expect(')');
    if (symFn[id]) e = inlineEnd(symFn[id] - 1);
    if (e) {
        d = inlineCall(symFn[id] - 1, e, av, n);
    }
    else {
        if (irArgN + n > irArgMax) fatal("program too big");
        base = irArgN;
        for (i = 0; i < n; i++) irArg[irArgN++] = av[i];
        d = newV();
        emit(iCall, d, id, base, n);
    }
    ty = rt;
    return extV(rt, d);
}

void primary() {
    int id, n, i, a;
    if (tok == kNum) {
        setVal(constV(tokVal), tLong);
        next();
    } else if (tok == kStr) {
        if (strPoolLen + tokLen > strPoolMax) fatal("string data too big");
        n = newLbl();
        a = newV();
        emit(iStrAddr, a, n, 0, 0);
        emit(iData, 0, n, strPoolLen, tokLen);
        for (i = 0; i < tokLen; i++) strPool[strPoolLen++] = strBuf[i];
        setVal(a, tChar + 8);
        next();
    } else if (tok == kSizeof) {
        next();
        expect('(');
        n = sizeOf(stars(baseType()));
        expect(')');
        setVal(constV(n), tLong);
    } else if (tok == kId) {
        id = lookup(tokName);
        next();
        if (tok == '(') {
            a = call(id);
            setVal(a, ty);
        } else if (id < 0) fatal("undefined identifier");
        else if (symKind[id] == sEnum) setVal(constV(symVal[id]), tLong);
        else if (symKind[id] == sFunc) fatal("function used as a value");
        else {
            if (symKind[id] == sLocal) a = addrLocal(symVal[id], symArr[id]);
            else a = addrGlobal(id);
            if (symArr[id]) setVal(a, symType[id] + 8);   // an array is its own address
            else setLv(a, symType[id]);
        }
    } else fatal("syntax error");
}

// ++/-- on an lvalue; post=1 yields the old value
void incDec(int op, int post) {
    int t = ty, addr = vr, old, nv, d = 1;
    if (!lv) fatal("lvalue required");
    if (t >= 8) d = sizeOf(t - 8);
    if (op == kDec) d = -d;
    old = loadV(t, addr);
    nv = binV('+', old, constV(d));
    storeV(t, addr, nv);
    if (post) setVal(old, t);
    else setVal(nv, t);
}

void postfixOps() {
    int t, sz, base, idx, addr, op;
    while (1) {
        if (tok == '[') {
            next();
            base = rvalue();
            t = ty;
            if (t < 8) fatal("subscript of non-pointer");
            sz = sizeOf(t - 8);
            expr();
            idx = rvalue();
            addr = binV('+', base, scaleV(idx, sz));
            expect(']');
            setLv(addr, t - 8);
        } else if (tok == kInc || tok == kDec) {
            op = tok;
            next();
            incDec(op, 1);
        } else break;
    }
}

void unary() {
    int t, a;
    if (tok == '-' || tok == '!' || tok == '~') {
        t = tok;
        next();
        unary();
        a = rvalue();
        if (t == '!') {
            setVal(unV('!', a), tLong);
        } else {
            setVal(unV(t, a), ty);
        }
    } else if (tok == '*') {
        next();
        unary();
        a = rvalue();
        if (ty < 8) fatal("dereference of non-pointer");
        setLv(a, ty - 8);
    } else if (tok == '&') {
        next();
        unary();
        if (!lv) fatal("cannot take address");
        lv = 0;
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
            a = extV(t, rvalue());
            setVal(a, t);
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

void binary(int minPrec) {
    int op, p, a, b, lt, rt, res, lend;
    unary();
    while (prec(tok) >= minPrec) {
        op = tok;
        p = prec(op);
        next();
        if (op == kAnd || op == kOr) {
            // short circuit: the right operand is skipped once the left one decides the result
            res = newV();
            lend = newLbl();
            emit(iConst, res, op == kOr, 0, 0);
            a = rvalue();
            if (op == kAnd) emit(iBz, 0, a, lend, 0);
            else emit(iBnz, 0, a, lend, 0);
            binary(p + 1);
            b = rvalue();
            if (op == kAnd) emit(iBz, 0, b, lend, 0);
            else emit(iBnz, 0, b, lend, 0);
            emit(iConst, res, op == kAnd, 0, 0);
            lbl(lend);
            setVal(res, tLong);
        } else {
            a = rvalue();
            lt = ty;
            binary(p + 1);
            b = rvalue();
            rt = ty;
            res = arithV(op, a, lt, b, rt);
            setVal(res, ty);
        }
    }
}

void assign() {
    int op, t, addr, cur, rhs, rt, val, res, v1, l1, l2;
    binary(1);
    if (tok == '?') {
        next();
        res = newV();
        l1 = newLbl();
        l2 = newLbl();
        jz(l1);
        assign();
        v1 = rvalue();
        emit(iMov, res, v1, 0, 0);
        jump(l2);
        lbl(l1);
        expect(':');
        assign();
        v1 = rvalue();
        emit(iMov, res, v1, 0, 0);
        lbl(l2);
        setVal(res, ty);
    } else if (tok == '=' || (tok >= kAddEq && tok <= kShrEq)) {
        op = tok;
        if (!lv) fatal("lvalue required");
        addr = vr;
        t = ty;
        next();
        if (op != '=') cur = loadV(t, addr);
        assign();
        rhs = rvalue();
        rt = ty;
        if (op == '=') val = rhs;
        else val = arithV(compoundOp(op), cur, t, rhs, rt);
        storeV(t, addr, val);
        setVal(val, t);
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

// an array size: an integer literal or an enum constant; consumes the closing ']'
int arraySize() {
    int n, id;
    if (tok == kNum) n = tokVal;
    else {
        id = tok == kId ? lookup(tokName) : -1;
        if (id < 0 || symKind[id] != sEnum) fatal("array size must be a constant");
        n = symVal[id];
    }
    next();
    expect(']');
    return n;
}

void localDecl() {
    int reg = 0, bt, t, id, n, sz, addr, v;
    if (tok == kRegister) {
        reg = 1;
        next();
    }
    bt = baseType();
    while (1) {
        t = stars(bt);
        if (tok != kId) fatal("variable name expected");
        id = addSym(tokName, sLocal, t, 0);
        next();
        sz = 8;
        if (tok == '[') {
            next();
            n = arraySize();
            symArr[id] = 1;
            sz = (n * sizeOf(t) + 7) & ~7;
        }
        locOff += sz;
        symVal[id] = -locOff;
        slotReg[locOff / 8] = reg;
        if (tok == '=') {
            if (symArr[id]) fatal("array initialiser not supported");
            next();
            assign();
            v = rvalue();
            addr = addrLocal(symVal[id], 0);
            storeV(t, addr, v);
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
    endScope(save);
}

void stmt() {
    int l1, l2, l3, l4, oldBrk, oldCont, save, v;
    if (tok == '{') compound();
    else if (isType(tok) || tok == kRegister) localDecl();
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
    } else if (tok == kWhile || tok == kFor || tok == kDo) {
        save = nsym;
        l1 = newLbl(); l2 = newLbl(); l3 = newLbl(); l4 = newLbl();
        oldBrk = brkLbl; oldCont = contLbl;
        if (tok == kDo) {
            // layout: l1: body; l3: cond; jnz l1; l2:
            next();
            lbl(l1);
            brkLbl = l2; contLbl = l3;
            stmt();
            expect(kWhile);
            lbl(l3);
            expect('(');
            expr();
            expect(')');
            expect(';');
            jnz(l1);
        } else if (tok == kWhile) {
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
            if (isType(tok) || tok == kRegister) localDecl();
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
        endScope(save);
    } else if (tok == kReturn) {
        next();
        v = -1;
        if (tok != ';') {
            expr();
            v = rvalue();
        }
        expect(';');
        emit(iRet, 0, v, 0, 0);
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
        id = addSym(tokName, sEnum, tLong, 0);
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

// parses the parameter list after the name; builds the IR of a function if a body follows
void funcDecl(char *nm, int rt) {
    int id = lookup(nm), save, n = 0, t, i, pid, start, c;
    if (id < 0 || symKind[id] != sFunc) id = addSym(nm, sFunc, rt, 0);
    save = nsym;
    locOff = 0;
    for (i = 0; i < slotsSz; i++) { slotReg[i] = 0; }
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
        endScope(save);
        return;
    }
    start = emit(iFunc, 0, id, 0, 0);
    nvreg = 0;
    for (i = 0; i < n; i++) emit(iSpill, 0, i, -8 * (i + 1), 0);   // parameter i is saved at rbp-8(i+1)
    labFirst[start] = labelCnt + 1;
    compound();
    c = constV(0);                      // falling off the end returns 0
    emit(iRet, 0, c, 0, 0);
    emit(iFuncEnd, 0, 0, 0, 0);
    irB[start] = locOff;                // the back end needs these once the body is known
    irK[start] = nvreg;
    labLast[start] = labelCnt;
    symFn[id] = start + 1;
    regBase[start] = regPoolN;
    for (i = 0; i < slotsSz; i++) {
        if (!slotReg[i]) continue;
        if (regPoolN >= regPoolMax) fatal("too many register locals");
        regPool[regPoolN++] = i;
    }
    regCnt[start] = regPoolN - regBase[start];
    endScope(save);
}

void topLevel() {
    int bt, t, id, n, neg;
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
            n = arraySize();
        }
        id = addSym(nm, sGlobal, t, (n > 0 ? n : 1) * sizeOf(t));
        symArr[id] = n > 0;
        if (tok == '=') {
            if (n > 0) fatal("array initialiser not supported");
            next();
            neg = tok == '-';
            if (neg) next();
            symInit[id] = neg ? -tokVal : tokVal;
            symHasInit[id] = 1;
            expect(kNum);
        }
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

// ---------------------------------------------------------------- FASM back end
// Each IR op is printed on its own: its operands are loaded into rax/rcx/rdx from their stack
// slots and the result is stored back into its slot. Vreg v has the slot rbp-(curLoc+8(v+1)),
// below the locals of its function. Each C function and global gets a "_" prefix, so it cannot
// collide with an assembler keyword; each function is wrapped in "if used", so FASM drops the ones
// nothing calls; string data and globals are placed at the end with 'postpone'.

char *loadOp(int s) { return s == 1 ? "movsx" : "mov"; }
char *sizeName(int s) { return s == 1 ? "byte" : "qword"; }

char *condName(int op) {                 // setcc suffix for a comparison operator
    if (op == '<') return "l";
    if (op == '>') return "g";
    if (op == kLe) return "le";
    if (op == kGe) return "ge";
    if (op == kEq) return "e";
    return "ne";
}

char *invCondName(int op) {              // the suffix for the opposite comparison
    if (op == '<') return "ge";
    if (op == '>') return "le";
    if (op == kLe) return "g";
    if (op == kGe) return "l";
    if (op == kEq) return "ne";
    return "e";
}

void ins(char *s) { printf("\t%s\n", s); }

void slot(int v) { printf("[rbp-%d]", curLoc + 8 * (v + 1)); }
char *tmpName(int r) { return r == 0 ? "r10" : "r11"; }
char *homeName(int j) {                  // the callee-saved registers that hold promoted locals
    if (j == 0) return "rbx";
    if (j == 1) return "r12";
    if (j == 2) return "r13";
    if (j == 3) return "r14";
    return "r15";
}

// the register holding vreg v, or 0 if it is a constant or lives in a stack slot
char *regOf(int v) {
    if (isK[v]) return 0;
    if (homeReg[v] >= 0) return homeName(homeReg[v]);
    if (tmpReg[v] >= 0) return tmpName(tmpReg[v]);
    return 0;
}

// a vreg is read into reg: a constant as an immediate, a promoted local from its register, a block-local
// temporary from its scratch register, else from its slot
void loadR(char *reg, int v) {
    if (heldSet && v == heldVreg) {      // the value is still in rax
        if (reg[1] != 'a') printf("\tmov %s,rax\n", reg);
    }
    else if (isK[v]) printf("\tmov %s,%ld\n", reg, kVal[v]);
    else if (homeReg[v] >= 0) printf("\tmov %s,%s\n", reg, homeName(homeReg[v]));
    else if (tmpReg[v] >= 0) printf("\tmov %s,%s\n", reg, tmpName(tmpReg[v]));
    else { printf("\tmov %s,qword ", reg); slot(v); printf("\n"); }
}

void storeR(int v, char *reg) {
    if (elideSet && v == elideVreg) {    // the next op reads it from rax, so it is not stored
        raxSet = 1;
        raxVreg = v;
        return;
    }
    if (homeReg[v] >= 0) printf("\tmov %s,%s\n", homeName(homeReg[v]), reg);
    else if (tmpReg[v] >= 0) printf("\tmov %s,%s\n", tmpName(tmpReg[v]), reg);
    else { printf("\tmov qword "); slot(v); printf(",%s\n", reg); }
    if (fwdSet && v == elideVreg && reg[1] == 'a') {   // rax still holds the value after the store
        raxSet = 1;
        raxVreg = v;
    }
}

// an immediate operand is used when the constant fits in 32 bits, as x86 sign-extends it
int immOk(int op, int b) {
    if (!isK[b] || kVal[b] < -2147483647 || kVal[b] > 2147483647) return 0;
    return op == '+' || op == '-' || op == '&' || op == '|' || op == '^' || isCmp(op);
}

// rax = rax * c, rax << c or rax >> c with the constant as an immediate; 0 if it does not apply
int asmMulShift(int op, long c) {
    long v = 1;
    int k = 0;
    if (op == kShl || op == kShr) {
        if (c < 0 || c > 63) return 0;
        printf("\t%s rax,%ld\n", op == kShl ? "shl" : "sar", c);
        return 1;
    }
    if (c > 0 && (c & (c - 1)) == 0) {       // a power of two is a shift
        while (v < c) {
            v = v * 2;
            k++;
        }
        if (k > 0) printf("\tshl rax,%d\n", k);
        return 1;
    }
    if (c >= -2147483647 && c <= 2147483647) {
        printf("\timul rax,rax,%ld\n", c);
        return 1;
    }
    return 0;
}

void asmBin(int i) {
    int op = irK[i], b = irB[i];
    long c;
    char *r = "rax";
    int inHome = 0;
    if (cmpBr[i] == 1) {                 // only the flags are needed: the branch after this op is a jcc
        char *lhs = regOf(irA[i]);
        if (heldSet && irA[i] == heldVreg) lhs = 0;   // a forwarded operand is only in rax, not its register
        if (!lhs) {
            loadR("rax", irA[i]);
            lhs = "rax";
        }
        if (immOk(op, b)) printf("\tcmp %s,%ld\n", lhs, kVal[b]);
        else {
            loadR("rcx", b);
            printf("\tcmp %s,rcx\n", lhs);
        }
        return;
    }
    // "d = t + c" with t and d in registers is one lea
    if (immOk(op, b) && (op == '+' || op == '-') && regOf(irDst[i]) && regOf(irA[i]) && irA[i] != irDst[i]
        && !(heldSet && irA[i] == heldVreg)) {   // a forwarded operand is only in rax, not its register
        c = op == '-' ? -kVal[b] : kVal[b];
        if (c >= 0) printf("\tlea %s,[%s+%ld]\n", regOf(irDst[i]), regOf(irA[i]), c);
        else printf("\tlea %s,[%s-%ld]\n", regOf(irDst[i]), regOf(irA[i]), -c);
        return;
    }
    // an immediate update of a promoted local is done in its own register: "i = t - 1" is "mov rbx,t; dec rbx"
    if (immOk(op, b) && !isCmp(op) && homeReg[irDst[i]] >= 0) {
        r = homeName(homeReg[irDst[i]]);
        inHome = 1;
        if (irA[i] != irDst[i]) loadR(r, irA[i]);
    }
    else loadR("rax", irA[i]);
    if (immOk(op, b)) {
        c = kVal[b];
        if (op == '+' && c == 1) printf("\tinc %s\n", r);
        else if (op == '+' && c == -1) printf("\tdec %s\n", r);
        else if (op == '-' && c == 1) printf("\tdec %s\n", r);
        else if (op == '-' && c == -1) printf("\tinc %s\n", r);
        else if (op == '+') printf("\tadd %s,%ld\n", r, c);
        else if (op == '-') printf("\tsub %s,%ld\n", r, c);
        else if (op == '&') printf("\tand %s,%ld\n", r, c);
        else if (op == '|') printf("\tor %s,%ld\n", r, c);
        else if (op == '^') printf("\txor %s,%ld\n", r, c);
        else printf("\tcmp rax,%ld\n\tset%s al\n\tmovzx rax,al\n", c, condName(op));
        if (!inHome) storeR(irDst[i], "rax");
        return;
    }
    if (isK[b] && (op == '*' || op == kShl || op == kShr) && asmMulShift(op, kVal[b])) {
        storeR(irDst[i], "rax");
        return;
    }
    loadR("rcx", b);
    if (op == '+') ins("add rax,rcx");
    else if (op == '-') ins("sub rax,rcx");
    else if (op == '&') ins("and rax,rcx");
    else if (op == '|') ins("or rax,rcx");
    else if (op == '^') ins("xor rax,rcx");
    else if (op == '*') ins("imul rax,rcx");
    else if (op == '/' || op == '%') {
        ins("cqo");
        ins("idiv rcx");
        if (op == '%') ins("mov rax,rdx");
    }
    else if (op == kShl) ins("shl rax,cl");
    else if (op == kShr) ins("sar rax,cl");
    else printf("\tcmp rax,rcx\n\tset%s al\n\tmovzx rax,al\n", condName(op));
    storeR(irDst[i], "rax");
}

void asmUn(int i) {
    loadR("rax", irA[i]);
    if (irK[i] == '-') ins("neg rax");
    else if (irK[i] == '~') ins("not rax");
    else {
        ins("test rax,rax");
        ins("sete al");
        ins("movzx rax,al");
    }
    storeR(irDst[i], "rax");
}

void asmSext(int i) {
    loadR("rax", irA[i]);
    ins("movsx rax,al");
    storeR(irDst[i], "rax");
}

void asmLoad(int i) {
    int s = irK[i];
    if (locAt[i]) printf("\t%s rax,%s [rbp%d]\n", loadOp(s), sizeName(s), locAt[i]);
    else {
        loadR("rax", irA[i]);
        printf("\t%s rax,%s [rax]\n", loadOp(s), sizeName(s));
    }
    storeR(irDst[i], "rax");
}
void asmStore(int i) {
    int s = irK[i];
    char *r = s == 1 ? "al" : "rax";
    if (locAt[i]) {
        loadR("rax", irB[i]);
        printf("\tmov %s [rbp%d],%s\n", sizeName(s), locAt[i], r);
    }
    else {
        loadR("rdx", irA[i]);
        loadR("rax", irB[i]);
        printf("\tmov %s [rdx],%s\n", sizeName(s), r);
    }
}

// System V call; the stack is aligned to 16 around the call by saving the old rsp on it
void asmCall(int i) {
    int k = irK[i], j;
    for (j = 0; j < k; j++) loadR(regName[argRegs[j]], irArg[irB[i] + j]);
    ins("xor eax,eax");                 // al = 0 for variadic callees
    ins("push rsp");
    ins("push qword [rsp]");
    ins("and rsp,-16");
    printf("\tcall _%s\n", symName[irA[i]]);
    ins("mov rsp,[rsp+8]");
    storeR(irDst[i], "rax");
}

void asmRet(int i) {
    int j;
    if (irA[i] >= 0) loadR("rax", irA[i]);
    for (j = 0; j < curHomes; j++) {     // restore the callee-saved registers this function used
        printf("\tmov %s,qword ", homeName(j));
        slot(curVregs - curHomes + j);
        printf("\n");
    }
    ins("leave");
    ins("ret");
}

// Block-local temporaries. A vreg written once and read later in the same basic block, with no call
// between the write and its last read, lives in r10 or r11 instead of its stack slot. Labels start a
// block, and jumps, branches and returns end one. Two scratch registers are enough for these short
// lifetimes; a temporary that finds both busy keeps its slot.
void allocTemps(int f, int nv) {
    int i, j, op, v, r, blk = 0, calls = 0, busy[2];
    for (v = 0; v < nv; v++) {
        tmpReg[v] = -1;
        tmpDef[v] = -1;
        tmpBlk[v] = 0;
        tmpCalls[v] = 0;
        tmpLast[v] = -1;
    }
    for (i = f + 1; irOp[i] != iFuncEnd; i++) {
        op = irOp[i];
        if (op == 0) continue;
        if (op == iLabel) blk++;
        // reads come before the write and before a call's own count, as the operands are read first
        if (readsA(i) && !isK[irA[i]] && homeReg[irA[i]] < 0) tmpUse(irA[i], i, blk, calls);
        if (readsB(i) && !isK[irB[i]] && homeReg[irB[i]] < 0) tmpUse(irB[i], i, blk, calls);
        if (op == iCall) {
            for (j = 0; j < irK[i]; j++) {
                v = irArg[irB[i] + j];
                if (!isK[v] && homeReg[v] < 0) tmpUse(v, i, blk, calls);
            }
            calls++;
        }
        if (writesDst(op) && !isK[irDst[i]] && homeReg[irDst[i]] < 0) {
            v = irDst[i];
            if (tmpDef[v] != -1) tmpDef[v] = -2;
            else {
                tmpDef[v] = i;
                tmpBlk[v] = blk;
                tmpCalls[v] = calls;
            }
        }
        if (op == iJmp || op == iBz || op == iBnz || op == iRet) blk++;
    }
    busy[0] = -1;
    busy[1] = -1;
    for (i = f + 1; irOp[i] != iFuncEnd; i++) {
        op = irOp[i];
        if (op == 0 || !writesDst(op)) continue;
        v = irDst[i];
        if (tmpDef[v] != i || tmpLast[v] < 0) continue;
        for (r = 0; r < 2; r++) if (busy[r] < i) break;
        if (r == 2) continue;
        tmpReg[v] = r;
        busy[r] = tmpLast[v];
    }
}

// records a read of vreg v by op i, which is in block blk after calls calls
void tmpUse(int v, int i, int blk, int calls) {
    if (tmpDef[v] < 0 || tmpBlk[v] != blk || calls - tmpCalls[v] > 0) tmpDef[v] = -2;
    tmpLast[v] = i;
}

// counts the reads of each vreg of the function starting at op f
void countUses(int f, int n) {
    int i, j;
    for (i = 0; i < n; i++) useCnt[i] = 0;
    for (i = f + 1; irOp[i] != iFuncEnd; i++) {
        if (irOp[i] == 0) continue;
        if (readsA(i)) useCnt[irA[i]]++;
        if (readsB(i)) useCnt[irB[i]]++;
        if (irOp[i] == iCall) {
            for (j = 0; j < irK[i]; j++) useCnt[irArg[irB[i] + j]]++;
        }
    }
}

void asmFunc(int i) {
    int j;
    curLoc = irB[i];
    curVregs = irK[i];
    curHomes = homeN;
    allocTemps(i, curVregs);
    countUses(i, curVregs);
    printf("\nif used _%s\n_%s:\n", symName[irA[i]], symName[irA[i]]);
    ins("push rbp");
    ins("mov rbp,rsp");
    printf("\tsub rsp,%d\n", (curLoc + 8 * curVregs + 15) & ~15);
    for (j = 0; j < curHomes; j++) {     // save the callee-saved registers in the slots of the homes
        printf("\tmov qword ");
        slot(curVregs - curHomes + j);
        printf(",%s\n", homeName(j));
    }
}

void asmData(int i) {
    int j;
    printf("postpone { L%ld: db ", irA[i]);
    for (j = 0; j < irK[i]; j++) printf("%d,", strPool[irB[i] + j]);
    printf("0 }\n");
}

// the next op that is not deleted
int nextLive(int i) {
    int j = i + 1;
    while (irOp[j] == 0) j++;
    return j;
}

// the next live op that is not a folded constant, which emits nothing and so leaves rax alone
int nextReader(int i) {
    int j = nextLive(i);
    while (irOp[j] == iConst && isK[irDst[j]]) j = nextLive(j);
    return j;
}

// the number of times op i reads vreg v
int readsOf(int i, int v) {
    return (readsA(i) && irA[i] == v) + (readsB(i) && irB[i] == v);
}

// a value-producing op whose result the next reading op reads once, and loads into rax before anything else
// writes rax, so rax still holds the value when that op starts
int forwardable(int i) {
    int op = irOp[i], v = irDst[i], j, rd;
    if (op != iConst && op != iMov && op != iBin && op != iUn && op != iSext && op != iLoad
        && op != iAddrLocal && op != iAddrGlobal && op != iStrAddr) return 0;
    if (isK[v] || homeReg[v] >= 0 || cmpBr[i] == 1) return 0;
    j = nextReader(i);
    rd = irOp[j];
    if (readsOf(j, v) != 1) return 0;
    if (rd == iStore) return 1;
    if (rd == iRet) return 1;
    if (rd == iLoad) return !locAt[j] && irA[j] == v;
    return (rd == iBin || rd == iUn || rd == iSext || rd == iMov) && irA[j] == v;
}

// the result is also not stored when this is its only read
int elidable(int i) {
    return forwardable(i) && useCnt[irDst[i]] == 1;
}

void asmRmw(int i) {
    if (irDst[i]) printf("\tadd %s [_%s],%ld\n", sizeName(irK[i]), symName[irDst[i] - 1], irB[i]);
    else printf("\tadd %s [rbp%d],%ld\n", sizeName(irK[i]), locAt[i], irB[i]);
}

void asmOp(int i) {
    int op = irOp[i];
    if (!(op == iConst && isK[irDst[i]])) {   // a folded constant emits nothing, so rax still holds its value
        heldSet = raxSet;
        heldVreg = raxVreg;
        raxSet = 0;
    }
    fwdSet = forwardable(i);
    elideSet = elidable(i);
    elideVreg = irDst[i];
    if (op == iConst) {
        if (!isK[irDst[i]]) {            // a constant is used as an immediate, so it needs no code
            printf("\tmov rax,%ld\n", irA[i]);
            storeR(irDst[i], "rax");
        }
    }
    else if (op == iMov) {
        if (regOf(irDst[i])) loadR(regOf(irDst[i]), irA[i]);
        else {
            loadR("rax", irA[i]);
            storeR(irDst[i], "rax");
        }
    }
    else if (op == iBin) asmBin(i);
    else if (op == iUn) asmUn(i);
    else if (op == iSext) asmSext(i);
    else if (op == iAddrLocal) {
        printf("\tlea rax,[rbp%ld]\n", irA[i]);
        storeR(irDst[i], "rax");
    }
    else if (op == iAddrGlobal) {
        printf("\tlea rax,[_%s]\n", symName[irA[i]]);
        storeR(irDst[i], "rax");
    }
    else if (op == iStrAddr) {
        printf("\tlea rax,[L%ld]\n", irA[i]);
        storeR(irDst[i], "rax");
    }
    else if (op == iLoad) asmLoad(i);
    else if (op == iStore) asmStore(i);
    else if (op == iRmw) asmRmw(i);
    else if (op == iCall) asmCall(i);
    else if (op == iLabel) printf("L%ld:\n", irA[i]);
    else if (op == iJmp) {
        if (irOp[nextLive(i)] != iLabel || irA[nextLive(i)] != irA[i]) printf("\tjmp L%ld\n", irA[i]);
    }
    else if (op == iBz || op == iBnz) {
        if (cmpBr[i] == 2) {             // the flags come from the compare just before this op
            printf("\tj%s L%ld\n", op == iBnz ? condName(irK[i]) : invCondName(irK[i]), irB[i]);
        }
        else {
            if (regOf(irA[i])) printf("\ttest %s,%s\n", regOf(irA[i]), regOf(irA[i]));
            else {
                loadR("rax", irA[i]);
                ins("test rax,rax");
            }
            if (op == iBz) printf("\tje L%ld\n", irB[i]);
            else printf("\tjne L%ld\n", irB[i]);
        }
    }
    else if (op == iRet) asmRet(i);
    else if (op == iSpill) {
        if (irK[i] == 1) printf("\tmov %s,%s\n", homeName(homeReg[irDst[i]]), regName[argRegs[irA[i]]]);
        else printf("\tmov qword [rbp%ld],%s\n", irB[i], regName[argRegs[irA[i]]]);
    }
    else if (op == iFunc) asmFunc(i);
    else if (op == iFuncEnd) printf("end if\n");
    else if (op == iData) asmData(i);
    else fatal("internal error: unknown IR op");
}

// ---- optimizer: rewrites each function's IR in place. A deleted op has irOp 0 and emitProgram skips it.
// Division and modulus are never folded or removed when they could trap; loads, stores and calls are kept.

// 0 if a <op> b must not be folded at compile time (division by 0, or -1 which can overflow)
int foldOk(int op, long b) { return (op != '/' && op != '%') || (b != 0 && b != -1); }

// Evaluates a <op> b the way the back end does at run time (shift counts are masked to 6 bits, as x86 does)
long foldBin(int op, long a, long b) {
    if (op == '+') return a + b;
    if (op == '-') return a - b;
    if (op == '*') return a * b;
    if (op == '/') return a / b;
    if (op == '%') return a % b;
    if (op == '&') return a & b;
    if (op == '|') return a | b;
    if (op == '^') return a ^ b;
    if (op == kShl) return a << (b & 63);
    if (op == kShr) return a >> (b & 63);
    if (op == '<') return a < b;
    if (op == '>') return a > b;
    if (op == kLe) return a <= b;
    if (op == kGe) return a >= b;
    if (op == kEq) return a == b;
    return a != b;
}

long foldUn(int op, long a) {
    if (op == '-') return -a;
    if (op == '~') return ~a;
    return a == 0;
}

int writesDst(int op) {
    return op == iConst || op == iMov || op == iBin || op == iUn || op == iSext || op == iAddrLocal || op == iAddrGlobal || op == iStrAddr || op == iLoad || op == iCall;
}

int readsA(int i) {
    int op = irOp[i];
    if (op == iRet) return irA[i] >= 0;
    if (locAt[i]) return 0;
    return op == iMov || op == iBin || op == iUn || op == iSext || op == iLoad || op == iStore || op == iBz || op == iBnz;
}

int readsB(int i) { return irOp[i] == iBin || irOp[i] == iStore; }

// an op whose only effect is writing dst, so it can be removed when dst is never read
int isPure(int i) {
    int op = irOp[i];
    if (op == iBin) return irK[i] != '/' && irK[i] != '%';
    return op == iConst || op == iMov || op == iUn || op == iSext || op == iAddrLocal || op == iAddrGlobal || op == iStrAddr;
}

void makeConst(int i, long v) {
    irOp[i] = iConst;
    irA[i] = v;
    irB[i] = 0;
    irK[i] = 0;
}

// Folds constants and branches, and drops unreachable code, in ops f+1 .. e-1 (n vregs).
// A vreg counts as constant only if one op writes it, so the results of && || ?: are never folded.
void foldFunc(int f, int e, int n) {
    int i, op, dead = 0, taken;
    for (i = 0; i < n; i++) {
        defCnt[i] = 0;
        isK[i] = 0;
    }
    for (i = f + 1; i < e; i++)
        if (irOp[i] && writesDst(irOp[i])) defCnt[irDst[i]]++;
    for (i = f + 1; i < e; i++) {
        op = irOp[i];
        if (op == 0) continue;
        if (op == iLabel) dead = 0;
        else if (dead) {
            irOp[i] = 0;
            continue;
        }
        if (op == iMov && isK[irA[i]]) makeConst(i, kVal[irA[i]]);
        else if (op == iBin && isK[irA[i]] && isK[irB[i]] && foldOk(irK[i], kVal[irB[i]]))
            makeConst(i, foldBin(irK[i], kVal[irA[i]], kVal[irB[i]]));
        else if (op == iUn && isK[irA[i]]) makeConst(i, foldUn(irK[i], kVal[irA[i]]));
        else if ((op == iBz || op == iBnz) && isK[irA[i]]) {
            taken = (kVal[irA[i]] != 0) == (op == iBnz);
            if (taken) {
                irOp[i] = iJmp;
                irA[i] = irB[i];
                irB[i] = 0;
                dead = 1;
            }
            else irOp[i] = 0;
        }
        else if (op == iJmp || op == iRet) dead = 1;
        if (irOp[i] == iConst && defCnt[irDst[i]] == 1 && homeReg[irDst[i]] < 0) {
            isK[irDst[i]] = 1;
            kVal[irDst[i]] = irA[i];
        }
    }
}

// Removes pure ops whose results are never read, repeating until nothing more can be removed.
void removeDead(int f, int e, int n) {
    int i, j, changed = 1;
    while (changed) {
        changed = 0;
        for (i = 0; i < n; i++) useCnt[i] = 0;
        for (i = f + 1; i < e; i++) {
            if (irOp[i] == 0) continue;
            if (readsA(i)) useCnt[irA[i]]++;
            if (readsB(i)) useCnt[irB[i]]++;
            if (irOp[i] == iCall) {
                for (j = 0; j < irK[i]; j++) useCnt[irArg[irB[i] + j]]++;
            }
        }
        for (i = f + 1; i < e; i++) {
            if (irOp[i] && isPure(i) && useCnt[irDst[i]] == 0) {
                irOp[i] = 0;
                changed = 1;
            }
        }
    }
}

// The source vreg that v can be read from instead, or -1. v must be a copy made by a mov in the current
// block (after position lbl) whose source and v have not been written since.
int copySrc(long v, int lbl) {
    int p = copyAt[v];
    if (p < 0 || p < lbl) return -1;
    if (lastDef[v] != p) return -1;
    if (lastDef[irA[p]] > p) return -1;
    return irA[p];
}

// After "d = mov s" with d a promoted local, later reads of s in the same block read d instead, until s or d
// is written again. The copy then has no other reader, so coalescing can write the value into d directly.
void homeFwdFunc(int f, int e) {
    int i, j, s, d;
    for (i = f + 1; i < e; i++) {
        if (irOp[i] != iMov || homeReg[irDst[i]] < 0 || irA[i] == irDst[i]) continue;
        s = irA[i];
        d = irDst[i];
        for (j = i + 1; j < e && irOp[j] != iLabel && irOp[j] != iFuncEnd; j++) {
            if (irOp[j] == 0) continue;
            if (readsA(j) && irA[j] == s) irA[j] = d;
            if (readsB(j) && irB[j] == s) irB[j] = d;
            if (irOp[j] == iJmp || irOp[j] == iBz || irOp[j] == iBnz || irOp[j] == iRet) break;
            if ((writesDst(irOp[j]) || irOp[j] == iSpill) && (irDst[j] == s || irDst[j] == d)) break;
        }
    }
}

// Block-local copy propagation: reads of a copy are replaced by its source.
void copyFunc(int f, int e, int n) {
    int i, j, op, lbl = f, s;
    for (i = 0; i < n; i++) {
        lastDef[i] = -1;
        copyAt[i] = -1;
    }
    for (i = f + 1; i < e; i++) {
        op = irOp[i];
        if (op == 0) continue;
        if (op == iLabel) lbl = i;
        if (readsA(i)) {
            s = copySrc(irA[i], lbl);
            if (s >= 0) irA[i] = s;
        }
        if (readsB(i)) {
            s = copySrc(irB[i], lbl);
            if (s >= 0) irB[i] = s;
        }
        if (op == iCall) {
            for (j = 0; j < irK[i]; j++) {
                s = copySrc(irArg[irB[i] + j], lbl);
                if (s >= 0) irArg[irB[i] + j] = s;
            }
        }
        if (writesDst(op)) {
            lastDef[irDst[i]] = i;
            copyAt[irDst[i]] = (op == iMov && irA[i] != irDst[i] && homeReg[irDst[i]] < 0) ? i : -1;
        }
    }
}

// Writes a result straight into the variable it is copied to: "t = a op b; d = mov t" becomes "d = a op b"
// when t has no other use. The two ops are adjacent, so nothing reads d in between.
void coalesceFunc(int f, int e, int n) {
    int i, j, p = -1;
    for (i = 0; i < n; i++) useCnt[i] = 0;
    for (i = f + 1; i < e; i++) {
        if (irOp[i] == 0) continue;
        if (readsA(i)) useCnt[irA[i]]++;
        if (readsB(i)) useCnt[irB[i]]++;
        if (irOp[i] == iCall) {
            for (j = 0; j < irK[i]; j++) useCnt[irArg[irB[i] + j]]++;
        }
    }
    for (i = f + 1; i < e; i++) {
        if (irOp[i] == 0) continue;
        if (irOp[i] == iMov && p >= 0 && writesDst(irOp[p]) && irDst[p] == irA[i] && useCnt[irA[i]] == 1 && irDst[i] != irA[i]) {
            irDst[p] = irDst[i];
            irOp[i] = 0;
            continue;
        }
        p = i;
    }
}

int homeOf(int s) {                      // the home index of a promoted slot, or -1
    int j;
    for (j = 0; j < homeN; j++) if (homeSlot[j] == s) return j;
    return -1;
}

// Keeps up to five scalar locals declared 'register' in callee-saved registers (homes, vregs n .. n+homeN-1).
// A local is eligible when its address is only ever used by loads and stores, so it has no other
// memory identity. Its loads and stores become moves; loads of 1 and 4 bytes still sign-extend, as memory does.
void promoteLocals(int f, int e, int n) {
    int i, j, v, s, lim, best, bestUse, op;
    for (i = 0; i < n; i++) {
        isAddr[i] = 0;
        isBad[i] = 0;
        okUse[i] = 0;
        homeReg[i] = -1;
    }
    lim = irB[f] / 8 + 2;
    if (lim >= slotsSz) { fatal("frame too large"); }
    for (s = 0; s < lim; s++) {
        offBad[s] = 0;
        offUse[s] = 0;
    }
    homeN = 0;
    for (i = f + 1; i < e; i++) {
        if (irOp[i] != iAddrLocal) { continue; }
        isAddr[irDst[i]] = 1;
        addrSlot[irDst[i]] = -irA[i] / 8;
        if (irK[i]) offBad[-irA[i] / 8] = 1;   // an array
    }
    for (i = f + 1; i < e; i++) {
        op = irOp[i];
        if (op == 0) continue;
        if (readsA(i) && isAddr[irA[i]]) {
            if (op == iLoad || op == iStore) okUse[irA[i]]++;
            else isBad[irA[i]] = 1;
        }
        if (readsB(i) && isAddr[irB[i]]) isBad[irB[i]] = 1;
        if (op == iCall) {
            for (j = 0; j < irK[i]; j++)
                if (isAddr[irArg[irB[i] + j]]) isBad[irArg[irB[i] + j]] = 1;
        }
    }
    for (v = 0; v < n; v++) {
        if (!isAddr[v]) continue;
        if (isBad[v]) offBad[addrSlot[v]] = 1;
        offUse[addrSlot[v]] += okUse[v];
    }
    for (j = 0; j < 5; j++) {
        best = -1;
        bestUse = 0;
        for (s = 1; s < lim; s++) {
            if (!offBad[s] && slotReg[s] && offUse[s] > bestUse) {
                best = s;
                bestUse = offUse[s];
            }
        }
        if (best < 0) break;
        homeSlot[j] = best;
        offUse[best] = -1;               // promoted; never chosen again
        homeN++;
    }
    for (j = 0; j < homeN; j++) homeReg[n + j] = j;
    for (i = f + 1; i < e; i++) {
        op = irOp[i];
        if (op == iAddrLocal) {
            if (homeOf(-irA[i] / 8) >= 0) irOp[i] = 0;
        }
        else if (op == iLoad && isAddr[irA[i]] && homeOf(addrSlot[irA[i]]) >= 0) {
            irA[i] = n + homeOf(addrSlot[irA[i]]);
            irOp[i] = irK[i] == 1 ? iSext : iMov;
        }
        else if (op == iStore && isAddr[irA[i]] && homeOf(addrSlot[irA[i]]) >= 0) {
            irDst[i] = n + homeOf(addrSlot[irA[i]]);
            irOp[i] = iMov;
            irA[i] = irB[i];
            irB[i] = 0;
            irK[i] = 0;
        }
        else if ((op == iLoad || op == iStore) && isAddr[irA[i]]) locAt[i] = -8 * addrSlot[irA[i]];
        else if (op == iSpill && homeOf(-irB[i] / 8) >= 0) {
            irDst[i] = n + homeOf(-irB[i] / 8);
            irK[i] = 1;                  // the back end moves the argument register into the home
        }
    }
    irK[f] = n + homeN;
}

// The nearest op before i that emits code: deleted ops and folded constants emit nothing.
int prevEmit(int i, int f) {
    int j = i - 1;
    while (j > f && (irOp[j] == 0 || (irOp[j] == iConst && isK[irDst[j]]))) j--;
    return j;
}

// The global whose address vreg v is set by an iAddrGlobal before op i, or -1.
int globalOf(int f, int i, int v) {
    int j;
    for (j = i - 1; j > f; j--)
        if (irOp[j] == iAddrGlobal && irDst[j] == v) return irA[j];
    return -1;
}

// "x += k" and "x++" on a stack slot or a global: a load, a constant add and a store of the same place become
// one add to memory. Only consecutive ops qualify, and the loaded and added values must have no other reader.
void rmwFunc(int f, int e, int n) {
    int i, q, r, k, d, g;
    countUses(f, n);
    for (i = f + 1; i < e; i++) {
        if (irOp[i] != iStore) continue;
        g = -1;
        if (!isAddr[irA[i]]) g = globalOf(f, i, irA[i]);
        else if (homeOf(addrSlot[irA[i]]) >= 0) continue;
        if (!isAddr[irA[i]] && g < 0) continue;
        q = prevEmit(i, f);
        if (q <= f || irOp[q] != iBin || (irK[q] != '+' && irK[q] != '-')) continue;
        if (irDst[q] != irB[i] || useCnt[irB[i]] != 1) continue;
        k = irB[q];
        if (!isK[k] || kVal[k] < -2147483647 || kVal[k] > 2147483647) continue;
        r = prevEmit(q, f);
        if (r <= f || irOp[r] != iLoad || irK[r] != irK[i]) continue;
        if (g < 0 ? irA[r] != irA[i] : globalOf(f, r, irA[r]) != g) continue;
        if (irDst[r] != irA[q] || useCnt[irA[q]] != 1) continue;
        d = irK[q] == '+' ? kVal[k] : -kVal[k];
        if (irK[i] == 1) d = d & 255;          // a byte is added to modulo 256
        irOp[r] = iRmw;
        irB[r] = d;
        irA[r] = 0;
        irDst[r] = g < 0 ? 0 : g + 1;          // 0: the stack slot at locAt; else the global symbol + 1
        irOp[q] = 0;
        irOp[i] = 0;
    }
}

// A post-decrement used as a branch test (while (i--)) copies i, decrements it, and tests the copy. The copy
// is zero exactly when the decremented value equals the decrement's addend a, so the test becomes a compare
// of the decremented value with a right before the branch, which fuseCmpFunc then turns into a jcc.
void cmpDecFunc(int f, int e) {
    int br, q, m, t, h, k;
    countUses(f, irK[f]);
    for (br = f + 1; br < e; br++) {
        if (irOp[br] != iBz && irOp[br] != iBnz) continue;
        t = irA[br];
        q = prevEmit(br, f);
        if (q <= f || irOp[q] != iBin || (irK[q] != '+' && irK[q] != '-')) continue;
        k = irB[q];
        h = irDst[q];
        if (irA[q] != h || !isK[k] || useCnt[k] != 1 || isK[t] || homeReg[t] >= 0 || useCnt[t] != 1) continue;
        m = prevEmit(q, f);
        if (m <= f || irOp[m] != iMov || irDst[m] != t || irA[m] != h) continue;
        kVal[k] = irK[q] == '+' ? kVal[k] : -kVal[k];
        irOp[br] = irOp[br] == iBz ? iBnz : iBz;   // the test is now "old == 0", so the sense flips
        irOp[m] = iBin;
        irK[m] = '+';
        irDst[m] = h;
        irA[m] = h;
        irB[m] = k;
        irK[q] = kEq;
        irDst[q] = t;
    }
}

// A comparison whose result is read only by the branch right after it is emitted as cmp + jcc. The compare
// keeps its flags for the branch, which is the next op that emits code. The branch's k field holds the operator.
void fuseCmpFunc(int f, int e, int n) {
    int i, j, p = -1;
    for (i = f + 1; i < e; i++) cmpBr[i] = 0;
    for (i = 0; i < n; i++) useCnt[i] = 0;
    for (i = f + 1; i < e; i++) {
        if (irOp[i] == 0) continue;
        if (readsA(i)) useCnt[irA[i]]++;
        if (readsB(i)) useCnt[irB[i]]++;
        if (irOp[i] == iCall) {
            for (j = 0; j < irK[i]; j++) useCnt[irArg[irB[i] + j]]++;
        }
    }
    for (i = f + 1; i < e; i++) {
        if (irOp[i] == 0) continue;
        if ((irOp[i] == iBz || irOp[i] == iBnz) && p >= 0 && irOp[p] == iBin && isCmp(irK[p]) && irDst[p] == irA[i] && useCnt[irA[i]] == 1 && homeReg[irDst[p]] < 0) {
            cmpBr[p] = 1;
            cmpBr[i] = 2;
            irK[i] = irK[p];
        }
        p = i;
    }
}

// A branch that skips over a jump (bz L1; jmp L2; L1:) becomes one branch on the opposite sense to L2, which
// keeps a loop's back edge a single jcc. The jump is deleted.
void invertBranchFunc(int f, int e) {
    int i, j, k;
    for (i = f + 1; i < e; i++) {
        if (irOp[i] != iBz && irOp[i] != iBnz) continue;
        j = nextLive(i);
        if (j >= e || irOp[j] != iJmp) continue;
        k = nextLive(j);
        if (k >= e || irOp[k] != iLabel || irA[k] != irB[i]) continue;
        irOp[i] = irOp[i] == iBz ? iBnz : iBz;
        irB[i] = irA[j];
        irOp[j] = 0;
    }
}

// Optimizes function f in place: promotes locals, folds constants, removes dead code.
void optimizeFunc(int f) {
    int e = f + 1, i;
    while (irOp[e] != iFuncEnd) e++;
    for (i = 0; i < slotsSz; i++) slotReg[i] = 0;
    for (i = 0; i < regCnt[f]; i++) slotReg[regPool[regBase[f] + i]] = 1;
    promoteLocals(f, e, irK[f]);
    foldFunc(f, e, irK[f]);
    rmwFunc(f, e, irK[f]);
    homeFwdFunc(f, e);
    copyFunc(f, e, irK[f]);
    coalesceFunc(f, e, irK[f]);
    removeDead(f, e, irK[f]);
    cmpDecFunc(f, e);
    invertBranchFunc(f, e);
    fuseCmpFunc(f, e, irK[f]);
}

// Output goes to stdout: FASM source for a standalone Linux x86-64 executable. The runtime (top of
// this file, in the same language) is compiled first, so no libc is needed.
void emitProgram() {
    int i, nFunc = 0, live = 0, maxVregs = 0, homes = 0;
    printf("format ELF64 executable 3\n");
    // table usage, known once compilation is done (used/max)
    for (i = 0; i < irN; i++) if (irOp[i] == iFunc) nFunc++;
    printf("; table usage after compilation\n");
    printf("; ir ops %d/%d, call args %d/%d\n", irN, irMax, irArgN, irArgMax);
    printf("; symbols %d/%d, functions %d, labels %d\n", nsym, symMax, nFunc, labelCnt);
    printf("; symbol names %d/%d bytes, string data %d/%d bytes\n", poolLen, poolMax, strPoolLen, strPoolMax);
    printf("entry start\nsegment readable executable\n");
    printf("start:\n\tmov rdi,[rsp]\n\tlea rsi,[rsp+8]\n\tcall _main\n\tmov rdi,rax\n\tcall _exit\n");
    // syscall(n, a, b, c) is the only code not written in C
    printf("if used _syscall\n_syscall:\n\tmov rax,rdi\n\tmov rdi,rsi\n\tmov rsi,rdx\n\tmov rdx,rcx\n\tsyscall\n\tret\nend if\n");
    for (i = 0; i < irN; i++) {
        if (irOp[i] == iFunc) {                  // a function's tables are only valid while it is printed
            optimizeFunc(i);
            if (irK[i] > maxVregs) maxVregs = irK[i];
            homes += homeN;
        }
        if (irOp[i]) { asmOp(i); live++; }
    }
    printf("postpone { segment readable writeable }\n");
    for (i = 0; i < nsym; i++)
        if (symKind[i] == sGlobal && symHasInit[i])
            printf("postpone { align 8\n_%s %s %ld }\n", symName[i], symVal[i] == 1 ? "db" : "dq", symInit[i]);
        else if (symKind[i] == sGlobal) printf("postpone { align 8\n_%s rb %ld }\n", symName[i], symVal[i]);
    // table usage, known only once the asm is generated
    printf("; table usage after asm generation\n");
    printf("; ir ops kept %d, removed by optimizer %d\n", live, irN - live);
    printf("; max vregs in a function %d/%d, promoted locals %d\n", maxVregs, vregTblSz, homes);
}

int main(int argc, char **argv) {
    char rtPath[256];
    int n;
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
    rtOnly = 1;
    compileFile(rtPath);
    rtOnly = 0;
    compileFile(argv[1]);
    emitProgram();
    return 0;
}
