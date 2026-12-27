// mcc.c - a small self-hosting C-subset compiler. See README.md for the supported subset.
// mcc writes FASM (flat assembler) source for a standalone Linux x86-64 executable.
// Bootstrap:  gcc -w -o mcc0 mcc.c   (mcc0 uses libc)
//             ./mcc0 mcc.c > mcc1.asm && fasm mcc1.asm mcc1 && chmod +x mcc1
// Use:        ./mcc prog.c > prog.asm && fasm prog.asm prog && chmod +x prog
//
// The runtime library is in "runtime.c". Programs include it themselves,
// There are no va_lists, so printf accepts at most 5 arguments after the format and dprintf at
// most 4 (they arrive in registers). The only non-C code is the _syscall function made by main().

#include "mcc.h"
#include "runtime.c"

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

int isBTWi(int n, int l, int h) { return ((l <= n) && (n <= h)); }
int isAlpha(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
int isDigit(int c) { return c >= '0' && c <= '9'; }

char *readFile(char *name) {
    int fd = open(name, O_RDONLY, 0);
    long n;
    char *buf;
    if (fd < 0) {
        dprintf(2, "mcc: cannot open %s\n", name);
        exit(1);
    }
    n = lseek(fd, 0, SEEK_END);
    lseek(fd, 0, SEEK_SET);
    buf = malloc(n + 1);
    n = read(fd, buf, n);
    buf[n] = 0;
    close(fd);
    return buf;
}

int addSym(char *name, int kind, int type, int val) {
    if (nsym >= SYM_MAX || poolLen + strlen(name) + 1 >= POOL_MAX) { fatal("symbol table full"); }
    strcpy(pool + poolLen, name);
    symName[nsym] = pool + poolLen;
    poolLen += strlen(name) + 1;
    symKind[nsym] = kind;
    symType[nsym] = type;
    symVal[nsym] = val;
    symArr[nsym] = 0;
    symParam[nsym] = 0;
    symReg[nsym] = 0;
    return nsym++;
}

int lookup(char *name) {
    for (int i = nsym - 1; i >= 0; i--) {
        if (strcmp(symName[i], name) == 0) { return i; }
    }
    return -1;
}

void initSyms() {
    regName[0] = "rax"; regName[1] = "rcx"; regName[2] = "rdx"; regName[3] = "rbx";
    regName[4] = "rsp"; regName[5] = "rbp"; regName[6] = "rsi"; regName[7] = "rdi";
    regName[8] = "r8";  regName[9] = "r9"; regName[10] = "r10"; regName[11] = "r11";
    regName[12] = "r12"; regName[13] = "r13"; regName[14] = "r14"; regName[15] = "r15";
    regName8[0] = "al";  regName8[1] = "cl";  regName8[2] = "dl";  regName8[3] = "bl";
    regName8[4] = "spl"; regName8[5] = "bpl"; regName8[6] = "sil"; regName8[7] = "dil";
    regName8[8] = "r8b"; regName8[9] = "r9b"; regName8[10] = "r10b"; regName8[11] = "r11b";
    regName8[12] = "r12b"; regName8[13] = "r13b"; regName8[14] = "r14b"; regName8[15] = "r15b";
    regName32[0] = "eax"; regName32[1] = "ecx"; regName32[2] = "edx"; regName32[3] = "ebx";
    regName32[4] = "esp"; regName32[5] = "ebp"; regName32[6] = "esi"; regName32[7] = "edi";
    regName32[8] = "r8d"; regName32[9] = "r9d"; regName32[10] = "r10d"; regName32[11] = "r11d";
    regName32[12] = "r12d"; regName32[13] = "r13d"; regName32[14] = "r14d"; regName32[15] = "r15d";
    argRegs[0] = RDI; argRegs[1] = RSI; argRegs[2] = RDX;     // rdi rsi rdx rcx r8 r9
    argRegs[3] = RCX; argRegs[4] = R8;  argRegs[5] = R9;
    calleeRegs[0] = RBX; calleeRegs[1] = R12; calleeRegs[2] = R13;
    addSym("if", sKw, 0, kIf);         addSym("else", sKw, 0, kElse);
    addSym("while", sKw, 0, kWhile);   addSym("for", sKw, 0, kFor);
    addSym("return", sKw, 0, kReturn); addSym("break", sKw, 0, kBreak);
    addSym("continue", sKw, 0, kContinue); addSym("goto", sKw, 0, kGoto);
    addSym("int", sKw, 0, kInt);       addSym("char", sKw, 0, kChar);
    addSym("long", sKw, 0, kLong);     addSym("void", sKw, 0, kVoid);
    addSym("enum", sKw, 0, kEnum);     addSym("sizeof", sKw, 0, kSizeof);
}

// ---------------------------------------------------------------- lexer
// '#include "file"' is supported; every other directive (incl. <...> includes) is ignored.
// The file name is relative to the current folder.
void directive() {
    char name[256];
    int n = 0;
    src++;
    if (strncmp(src, "include \"", 9) == 0) {
        src += 9;
        while (*src && *src != '"') { name[n++] = *src++; } src++;
        name[n] = 0;
        while (*src && *src != '\n') { src++; }
        if (incDepth >= INC_DEPTH_MAX) { fatal("includes nested too deeply"); }
        incStack[incDepth++] = src;
        src = readFile(name);
    } else {
        while (*src && *src != '\n') { src++; }
    }
}

int esc(int c) {
    if (c == 'n') { return 10; }
    if (c == 't') { return 9; }
    if (c == 'r') { return 13; }
    if (c == '0') { return 0; }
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
        else if (c == ' ' || c == '\t' || c == '\r') { src++; }
        else if (c == '/' && src[1] == '/') { while (*src && *src != '\n') { src++; } }
        else if (c == '#') { directive(); }
        else if (c == 0 && incDepth > 0) { src = incStack[--incDepth]; }
        else break;
    }
    if (c == 0) { tok = kEof; return; }
    if (isAlpha(c)) {
        n = 0;
        while (isAlpha(*src) || isDigit(*src)) {
            if (n >= TOK_NAME_MAX - 1) fatal("identifier too long");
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
        } else {
            while (isDigit(*src)) { tokVal = tokVal * 10 + *src++ - '0'; }
        }
        tok = kNum;
        return;
    }
    if (c == '\'') {
        src++;
        tokVal = *src++;
        if (tokVal == '\\') { tokVal = esc(*src++); }
        src++;
        tok = kNum;
        return;
    }
    if (c == '"') {
        src++;
        n = 0;
        while (*src != '"') {
            if (*src == 0 || n >= STR_BUF_MAX - 1) { fatal("bad string literal"); }
            c = *src++;
            if (c == '\\') { c = esc(*src++); }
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
        { return; }
    tok = c;
    src++;
}

// ---------------------------------------------------------------- intermediate representation
// The parser calls emit, which expands each op into register-level entries (see emit below) and
// appends them to the IR. emitFunction then prints FASM for that function, so the IR is the only
// thing that knows how the stack machine is laid out.
// Every op works on the machine stack: operands are popped, the result is pushed. rax, rcx and
// rdx are scratch registers, so values are never kept in them between ops.
// ---- begin intermediate representation ----

void setIR(int ir, int op, long a, long b, long c) {
    irOp[ir] = op; irA[ir] = a; irB[ir] = b; irC[ir] = c;
}

void emitIR(int op, long a, long b, long c) {
    if (irLen >= IR_MAX) { fatal("function too large"); }
    setIR(irLen++, op, a, b, c);
}

void ins(char *s) { printf("\t%s\n", s); }
char *rn(int r) { return regName[r]; }
char *sizeName(int s) { return (s == 1) ? "byte"  : (s == 4) ? "dword"  : "qword"; }
char *loadOp(int s)   { return (s == 1) ? "movsx" : (s == 4) ? "movsxd" : "mov"; }

char *aluName(int op) {
    if (op == '+') { return "add"; }
    if (op == '-') { return "sub"; }
    if (op == '&') { return "and"; }
    if (op == '|') { return "or"; }
    return "xor";
}

char *cmpName(int op) {                          // condition suffix for setcc
    if (op == '<') { return "l"; }
    if (op == '>') { return "g"; }
    if (op == kLe) { return "le"; }
    if (op == kGe) { return "ge"; }
    if (op == kEq) { return "e"; }
    return "ne";
}

char *jccName(int op, int onTrue) {              // condition suffix for jcc; the inverse when !onTrue
    if (op == '<') { return onTrue ? "l" : "ge"; }
    if (op == '>') { return onTrue ? "g" : "le"; }
    if (op == kLe) { return onTrue ? "le" : "g"; }
    if (op == kGe) { return onTrue ? "ge" : "l"; }
    if (op == kEq) { return onTrue ? "e" : "ne"; }
    return onTrue ? "ne" : "e";
}

int invertCmp(int op) {                          // the comparison that holds when op does not
    if (op == '<') { return kGe; }
    if (op == '>') { return kLe; }
    if (op == kLe) { return '>'; }
    if (op == kGe) { return '<'; }
    if (op == kEq) { return kNe; }
    return kEq;
}

void signExt(int t) {                            // sign-extend rax from type t (only char and int need it)
    if (t == tChar) { ins("movsx rax,al"); }
    else if (t == tInt) { ins("movsxd rax,eax"); }
}

// rax = left, rcx = right; leaves left <op> right in rax
void emitBin(int op) {
    if (op == '*') { ins("imul rax,rcx"); }
    else if (op == '/' || op == '%') {
        ins("cqo");
        ins("idiv rcx");
        if (op == '%') ins("mov rax,rdx");
    }
    else if (op == kShl) { ins("shl rax,cl"); }
    else if (op == kShr) { ins("sar rax,cl"); }
    else if (op == '+' || op == '-' || op == '&' || op == '|' || op == '^') {
        printf("\t%s rax,rcx\n", aluName(op));
    } else {
        printf("\tcmp rax,rcx\n\tset%s al\n", cmpName(op));
        ins("movzx rax,al");
    }
}

// The arguments are already in their registers. No libc or SSE is used, so rsp is not aligned. Result in rax.
void emitCall(int id, int rt) {
    ins("xor eax,eax");                          // al = 0 for variadic callees
    printf("\tcall _%s\n", symName[id]);
    signExt(rt);
}

// prints one IR op; the pushes and pops are already explicit iPushReg/iPopReg ops
void emitOp(int op, long a, long b, long c) {
    int s = sizeOf(a);
    if (op == iPushLit) { printf("\tpush %ld\n", a); }
    else if (op == iMovALit) { printf("\tmov %s,%ld\n", rn(a), b); }
    else if (op == iMovAB) { printf("\tmov %s,%s\n", rn(a), rn(b)); }
    else if (op == iSubRsp) { printf("\tsub rsp,%ld\n", a); }
    else if (op == iPushTop) { printf("\tpush qword [rsp]\n"); }
    else if (op == iPushReg) { printf("\tpush %s\n", rn(a)); }
    else if (op == iPopReg) { printf("\tpop %s\n", rn(a)); }
    else if (op == iAddrLocal) { printf("\tlea rax,[rbp%ld]\n", a); }
    else if (op == iAddrGlobal) { printf("\tlea rax,[_%s]\n", symName[a]); }
    else if (op == iAddrStr) { printf("\tlea rax,[L%ld]\n", a); }
    else if (op == iPushLocal) { printf("\t%s rax,%s [rbp%ld]\n", loadOp(sizeOf(b)), sizeName(sizeOf(b)), a); }
    else if (op == iLoadGlobal) { printf("\t%s rax,%s [_%s]\n", loadOp(sizeOf(b)), sizeName(sizeOf(b)), symName[a]); }
    else if (op == iIncGlobal) {
        int t = c / 4, mode = c % 4, gs = sizeOf(t);
        if (mode == 2) { printf("\t%s rdx,%s [_%s]\n", loadOp(gs), sizeName(gs), symName[a]); }
        if (b == 1) { printf("\tinc %s [_%s]\n", sizeName(gs), symName[a]); }
        else if (b == -1) { printf("\tdec %s [_%s]\n", sizeName(gs), symName[a]); }
        else { printf("\tadd %s [_%s],%ld\n", sizeName(gs), symName[a], b); }
        if (mode == 1) { printf("\t%s rax,%s [_%s]\n", loadOp(gs), sizeName(gs), symName[a]); }
    }
    else if (op == iJcc) { printf("\tcmp rax,rcx\n\tj%s L%ld\n", jccName(b, c), a); }
    else if (op == iJccLit) { printf("\tcmp rax,%ld\n\tj%s L%ld\n", b, jccName(c, 1), a); }
    else if (op == iLoad) { printf("\t%s rax,%s [rax]\n", loadOp(s), sizeName(s)); }
    else if (op == iStore) { printf("\tmov %s [rdx],%s\n", sizeName(s), s == 1 ? "al" : s == 4 ? "eax" : "rax"); } else if (op == iDrop) { ins("add rsp,8"); }
    else if (op == iBin) { emitBin(a); }
    else if (op == iNeg) { ins("neg rax"); }
    else if (op == iNot) { ins("not rax"); }
    else if (op == iSext) { signExt(a); }
    else if (op == iLabel) { printf("L%ld:\n", a); }
    else if (op == iJump) { printf("\tjmp L%ld\n", a); }
    else if (op == iJz) { printf("\ttest %s,%s\n\tje L%ld\n", rn(b), rn(b), a); }
    else if (op == iJnz) { printf("\ttest %s,%s\n\tjne L%ld\n", rn(b), rn(b), a); }
    else if (op == iCall) { emitCall(a, c); }
    else if (op == iRet) { ins("ret"); }
    else if (op == iParam) { printf("\tmov qword [rbp%ld],%s\n", a, rn(argRegs[b])); }
    else if (op == iSaveReg) { printf("\tmov qword [rbp%ld],%s\n", b, rn(a)); }
    else if (op == iRestoreReg) { printf("\tmov %s,qword [rbp%ld]\n", rn(a), b); }
    else if (op == iIncReg) {
        int t = c / 4, mode = c % 4;
        if (mode == 2) { printf("\tpush %s\n", rn(a)); }
        if (b == 1) { printf("\tinc %s\n", rn(a)); }
        else if (b == -1) { printf("\tdec %s\n", rn(a)); }
        else { printf("\tadd %s,%ld\n", rn(a), b); }
        if (t == tChar) { printf("\tmovsx %s,%s\n", rn(a), regName8[a]); }
        else if (t == tInt) { printf("\tmovsxd %s,%s\n", rn(a), regName32[a]); }
        if (mode == 1) { printf("\tpush %s\n", rn(a)); }
    }
    else if (op == iIncLocal) {
        int t = c / 4, mode = c % 4, ls = sizeOf(t);
        if (mode == 2) { printf("\t%s rdx,%s [rbp%ld]\n", loadOp(ls), sizeName(ls), a); }
        if (b == 1) { printf("\tinc %s [rbp%ld]\n", sizeName(ls), a); }
        else if (b == -1) { printf("\tdec %s [rbp%ld]\n", sizeName(ls), a); }
        else { printf("\tadd %s [rbp%ld],%ld\n", sizeName(ls), a, b); }
        if (mode == 1) { printf("\t%s rax,%s [rbp%ld]\n", loadOp(ls), sizeName(ls), a); }
    }
    else if (op == iIncMem) {
        if (c == 2) { printf("\t%s rdx,%s [rax]\n", loadOp(s), sizeName(s)); }
        if (b == 1) { printf("\tinc %s [rax]\n", sizeName(s)); }
        else if (b == -1) { printf("\tdec %s [rax]\n", sizeName(s)); }
        else { printf("\tadd %s [rax],%ld\n", sizeName(s), b); }
        if (c == 1) { printf("\t%s rax,%s [rax]\n", loadOp(s), sizeName(s)); }
    } else if (op == iNoop) {}
}

void popReg(int r) { emitIR(iPopReg, r, 0, 0); }
void pushReg(int r) { emitIR(iPushReg, r, 0, 0); }

void unaryOp(int op, long a, long b, long c) {
    popReg(RAX);
    emitIR(op, a, b, c);
    pushReg(RAX);
}

void emit(int op, long a, long b, long c) {
    if (op == iPushLit) {
        if (isBTWi(a, -1000000000, 1000000000)) { emitIR(iPushLit, a, 0, 0); }
        else {
            emitIR(iMovALit, RAX, a, 0);
            pushReg(RAX);
        }
    } else if (op == iAddrLocal || op == iAddrGlobal || op == iAddrStr) {
        emitIR(op, a, b, c);
        pushReg(RAX);
    } else if (op == iPushLocal) {
        emitIR(op, a, b, c);
        pushReg(RAX);
    } else if (op == iLoad || op == iNeg || op == iNot || op == iSext) { unaryOp(op, a, b, c); }
    else if (op == iJz || op == iJnz) {
        popReg(RAX);
        emitIR(op, a, b, c);
    } else if (op == iRet) {
        popReg(RAX);         // the return value
        emitIR(iMovAB, RSP, RBP, 0);
        popReg(RBP);
        emitIR(iRet, 0, 0, 0);
    } else if (op == iStore) {
        popReg(RAX);
        popReg(RDX);
        emitIR(op, a, b, c);
        pushReg(RAX);
    } else if (op == iBin) {
        popReg(RCX);
        popReg(RAX);
        emitIR(op, a, b, c);
        pushReg(RAX);
    } else if (op == iSwap) {
        popReg(RAX);
        popReg(RCX);
        pushReg(RAX);
        pushReg(RCX);
    } else if (op == iCall) {
        for (int k = b - 1; k >= 0; k--) { popReg(argRegs[k]); }  // arguments, last one first
        emitIR(op, a, b, c);
        pushReg(RAX);
    } else if (op == iIncMem) {
        popReg(RAX);
        emitIR(op, a, b, c);
        if (c == 1) pushReg(RAX);
        else if (c == 2) pushReg(RDX);
    } else emitIR(op, a, b, c);
}

// string data is placed at the end of the function with postpone, like the rest of its data
void emitString(long label, long off, long len) {
    printf("postpone { L%ld: db ", label);
    for (long k = 0; k < len; k++) { printf("%d,", strPool[off + k]); }
    printf("0 }\n");
}

// a <op> b, computed the same way emitBin computes it at runtime
long foldBin(int op, long a, long b) {
    if (op == '*')  { return a * b; }
    if (op == '/')  { return a / b; }
    if (op == '%')  { return a % b; }
    if (op == kShl) { return a << b; }
    if (op == kShr) { return a >> b; }
    if (op == '+')  { return a + b; }
    if (op == '-')  { return a - b; }
    if (op == '&')  { return a & b; }
    if (op == '|')  { return a | b; }
    if (op == '^')  { return a ^ b; }
    if (op == '<')  { return a < b; }
    if (op == '>')  { return a > b; }
    if (op == kLe)  { return a <= b; }
    if (op == kGe)  { return a >= b; }
    if (op == kEq)  { return a == b; }
    return a != b;
}

// operands are ints, so the only folds that can go wrong are division by zero, out-of-range
// shift counts, and a result that does not fit in an int (irA is an int)
int canBeFolded(int op, long a, long b) {
    if ((op == '/' || op == '%') && b == 0) { return 0; }
    if ((op == kShl || op == kShr) && !isBTWi(b, 0, 30)) { return 0; }
    return isBTWi(foldBin(op, a, b), -INT32_MAX, INT32_MAX);
}

// index of the first instruction at or after n that is not an iNoop (irLen if there is none)
int nextOp(int n) {
    while (n < irLen && irOp[n] == iNoop) { n++; }
    return n;
}

// true if op n only writes register other than r (or a frame slot), so a push of r can move past it
int leavesReg(int n, int r) {
    return (irOp[n] == iMovALit || irOp[n] == iSaveReg || irOp[n] == iRestoreReg) && irA[n] != r;
}

// IR-to-IR optimizations; runs on one function's IR before it is emitted
int optimizeFunction() {
    int isOptimized = 0, i = 0, n = 0, j;
    while (i < irLen) {
        n = nextOp(i + 1);
        if (n >= irLen) { i++; continue; }
        if ((irOp[i] == iRet || irOp[i] == iJump) && irOp[n] != iLabel) {
            // nothing can reach the code after an unconditional exit up to the next label
            printf("; unreachable code after %d ->noop\n", i);
            for (j = n; j < irLen && irOp[j] != iLabel; j++) { irOp[j] = iNoop; }
            isOptimized = 1;
        } else if ((irOp[i] == iPushReg) && (irOp[n] == iPopReg)) {
            if (irA[i] == irA[n]) {
                printf("; push/pop ->noop at %d\n", i);
                irOp[i] = iNoop;
                irOp[n] = iNoop;
            } else {
                printf("; push/pop ->mov at %d\n", i);
                setIR(i, iMovAB, irA[n], irA[i], irC[i]);
                irOp[n] = iNoop;
            }
            isOptimized = 1;
        } else if (irOp[i] == iPushReg && leavesReg(n, irA[i])) {
            j = n;
            while (j < irLen && leavesReg(j, irA[i])) { j = nextOp(j + 1); }
            if (j < irLen && irOp[j] == iPopReg && irA[j] == irA[i]) {
                printf("; push/pop around moves and saves ->noop at %d\n", i);
                irOp[i] = iNoop;
                irOp[j] = iNoop;
                isOptimized = 1;
            }
        } else if (irOp[i] == iMovAB && irA[i] == RAX && (irOp[n] == iJz || irOp[n] == iJnz) && irB[n] == RAX) {
            printf("; movAB/jz -> test source register at %d\n", i);
            irB[n] = irB[i];
            irOp[i] = iNoop;
            isOptimized = 1;
        } else if (irOp[i] == iPushLit && irOp[n] == iPopReg) {
            printf("; pushLit/popReg -> movALit at %d\n", i);
            setIR(i, iMovALit, irA[n], irA[i], irC[i]);
            irOp[n] = iNoop;
            isOptimized = 1;
        } else if ((irOp[i] == iPushReg || irOp[i] == iPushLit) && irOp[n] == iDrop) {
            printf("; dropping the value pushed at %d\n", i);
            irOp[i] = iNoop;
            irOp[n] = iNoop;
            isOptimized = 1;
        } else if (irOp[i] == iAddrLocal && irOp[n] == iLoad) {
            // iPushLocal only loads rax, so the value is the same whatever follows the iLoad
            printf("; addrLocal/load -> pushLocal at %d\n", i);
            irB[i] = irA[n];
            irOp[i] = iPushLocal;
            irOp[n] = iNoop;
            isOptimized = 1;
        } else if (irOp[i] == iAddrLocal && irOp[n] == iIncMem) {
            // the increment goes straight to the local; a pushed result that is dropped is removed first
            j = nextOp(n + 1);
            int k = nextOp(j + 1);
            if (irC[n] != 0 && j < irLen && irOp[j] == iPushReg && irA[j] == (irC[n] == 2 ? RDX : RAX) && k < irLen && irOp[k] == iDrop) {
                irC[n] = 0;
                irOp[j] = iNoop;
                irOp[k] = iNoop;
            }
            printf("; addrLocal/incMem -> incLocal at %d\n", i);
            setIR(i, iIncLocal, irA[i], irB[n], irA[n] * 4 + irC[n]);
            irOp[n] = iNoop;
            isOptimized = 1;
        } else if (irOp[i] == iAddrGlobal && irOp[n] == iLoad) {
            printf("; addrGlobal/load -> loadGlobal at %d\n", i);
            irB[i] = irA[n];
            irOp[i] = iLoadGlobal;
            irOp[n] = iNoop;
            isOptimized = 1;
        } else if (irOp[i] == iAddrGlobal && irOp[n] == iIncMem) {
            // same as the local case: a pushed result that is dropped is removed first
            j = nextOp(n + 1);
            int k = nextOp(j + 1);
            if (irC[n] != 0 && j < irLen && irOp[j] == iPushReg && irA[j] == (irC[n] == 2 ? RDX : RAX) && k < irLen && irOp[k] == iDrop) {
                irC[n] = 0;
                irOp[j] = iNoop;
                irOp[k] = iNoop;
            }
            printf("; addrGlobal/incMem -> incGlobal at %d\n", i);
            setIR(i, iIncGlobal, irA[i], irB[n], irA[n] * 4 + irC[n]);
            irOp[n] = iNoop;
            isOptimized = 1;
        } else if (irOp[i] == iBin && (irA[i] == '<' || irA[i] == '>' || irA[i] == kLe || irA[i] == kGe || irA[i] == kEq || irA[i] == kNe) && (irOp[n] == iJz || irOp[n] == iJnz) && irB[n] == RAX) {
            // the flags from cmp go straight to the jump; the 0/1 result is not needed
            printf("; compare/jump -> jcc at %d\n", i);
            setIR(i, iJcc, irA[n], irA[i], irOp[n] == iJnz);
            irOp[n] = iNoop;
            isOptimized = 1;
        } else if (irOp[i] == iMovALit && irA[i] == RCX && irOp[n] == iJcc && isBTWi(irB[i], -INT32_MAX, INT32_MAX)) {
            // cmp rax,imm replaces mov rcx,imm + cmp rax,rcx; the operator is read before irB is overwritten
            printf("; movALit rcx/jcc -> jccLit at %d\n", i);
            int cmpOp = irB[n];
            irB[n] = irB[i];
            irC[n] = irC[n] ? cmpOp : invertCmp(cmpOp);
            irOp[n] = iJccLit;
            irOp[i] = iNoop;
            isOptimized = 1;
        } else if (irOp[i] == iIncReg && irC[i] % 4 != 0 && irOp[n] == iDrop) {
            printf("; dropping the value of iIncReg at %d\n", i);
            irC[i] -= irC[i] % 4;
            irOp[n] = iNoop;
            isOptimized = 1;
        } else if (irOp[i] == iIncMem && (irC[i] == 1 || irC[i] == 2) && irOp[n] == iPushReg && irA[n] == (irC[i] == 2 ? RDX : RAX)) {
            j = nextOp(n + 1);
            if (j < irLen && irOp[j] == iDrop) {
                printf("; dropping the value of iIncMem at %d\n", i);
                irC[i] = 0;
                irOp[n] = iNoop;
                irOp[j] = iNoop;
                isOptimized = 1;
            }
        }
        i++;
    }
    return isOptimized;
}

void initIrNames() {
    irNames[iPushLit] = "iPushLit";          irNames[iPushReg] = "iPushReg";
    irNames[iPopReg] = "iPopReg";            irNames[iAddrLocal] = "iAddrLocal";
    irNames[iAddrGlobal] = "iAddrGlobal";    irNames[iAddrStr] = "iAddrStr";
    irNames[iPushLocal] = "iPushLocal";      irNames[iMovALit] = "iMovALit";
    irNames[iMovAB] = "iMovAB";              irNames[iLoad] = "iLoad";
    irNames[iStore] = "iStore";              irNames[iPushTop] = "iPushTop";
    irNames[iSwap] = "iSwap";                irNames[iDrop] = "iDrop";
    irNames[iBin] = "iBin";                  irNames[iNeg] = "iNeg";
    irNames[iNot] = "iNot";                  irNames[iSext] = "iSext";
    irNames[iLabel] = "iLabel";              irNames[iJump] = "iJump";
    irNames[iJz] = "iJz";                    irNames[iJnz] = "iJnz";
    irNames[iCall] = "iCall";                irNames[iRet] = "iRet";
    irNames[iParam] = "iParam";              irNames[iIncMem] = "iIncMem";
    irNames[iNoop] = "iNoop";                irNames[iSubRsp] = "iSubRsp";
    irNames[iSaveReg] = "iSaveReg";          irNames[iRestoreReg] = "iRestoreReg";
    irNames[iIncReg] = "iIncReg";            irNames[iIncLocal] = "iIncLocal";
    irNames[iLoadGlobal] = "iLoadGlobal";    irNames[iIncGlobal] = "iIncGlobal";
    irNames[iJcc] = "iJcc";                  irNames[iJccLit] = "iJccLit";
}

// Output IRs for analysis and debugging purposes
void outputIRs(int id) {
    printf("; _%s\n", symName[id], symName[id]);
    for (int i = 0; i < irLen; i++) {
        char *irName = irNames[irOp[i]];
        printf("; %d: %s %d %d %d\n", i, irName, irA[i], irB[i], irC[i]);
    }
}

void emitFunction(int id) {
    outputIRs(id);
    printf("if used _%s\n_%s:\n", symName[id], symName[id]);
    for (int i = 0; i < irLen; i++) { emitOp(irOp[i], irA[i], irB[i], irC[i]); }
    for (int i = 0; i < irLen; i++) {
        if (irOp[i] == iAddrStr) { emitString(irA[i], irB[i], irC[i]); }
    }
    printf("end if\n");
}

// ---- end intermediate representation ----
// ---------------------------------------------------------------- types

int sizeOf(int t) {
    if (t >= 8) { return 8; }
    if (t == tChar) { return 1; }
    if (t == tInt) { return 4; }
    if (t == tLong) { return 8; }
    return 1;
}

int isType(int t) { return t == kInt || t == kChar || t == kLong || t == kVoid; }

int baseType() {
    int t = 0;
    if (tok == kChar) { t = tChar; }
    else if (tok == kInt) { t = tInt; }
    else if (tok == kLong) { t = tLong; }
    else if (tok == kVoid) { t = tVoid; }
    else { fatal("type expected"); }
    next();
    return t;
}

int stars(int t) {
    while (tok == '*') { t += 8; next(); }
    return t;
}

int newLbl() { return ++labelCnt; }      // labels start at 1, so 0 can mean "no loop"

// A goto label is an identifier followed by ':' at the start of a statement. The lexer has only one
// token of lookahead, so this peeks at the raw source after the identifier.
// Blanks, newlines and // comments are skipped; #include between the label and ':' is not handled.
int labelAhead() {
    char *p = src;
    while (1) {
        if (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') { p++; }
        else if (*p == '/' && p[1] == '/') { while (*p && *p != '\n') { p++; } }
        else { return *p == ':'; }
    }
}

// Returns the IR label for a goto label, creating it on first use, since a goto can precede its label.
int labelFor(char *name, int define) {
    int i;
    for (i = 0; i < nLbls; i++) {
        if (strcmp(lblNames + i * TOK_NAME_MAX, name) == 0) { break; }
    }
    if (i == nLbls) {
        if (nLbls == LABEL_MAX) { fatal("too many goto labels in function"); }
        strcpy(lblNames + i * TOK_NAME_MAX, name);
        lblNum[i] = newLbl();
        lblDefined[i] = 0;
        nLbls++;
    }
    if (define) {
        if (lblDefined[i]) {
            dprintf(2, "mcc: line %d: duplicate label %s\n", line, name);
            exit(1);
        }
        lblDefined[i] = 1;
    }
    return lblNum[i];
}

// ---------------------------------------------------------------- expressions
// Each expression leaves one value on the IR stack. If lv is set, the value is an lvalue and the
// stack holds its address instead; rv() turns that into the value.

int prec(int t) {
    if (t == kOr) { return 1; }
    if (t == kAnd) { return 2; }
    if (t == '|') { return 3; }
    if (t == '^') { return 4; }
    if (t == '&') { return 5; }
    if (t == kEq || t == kNe) { return 6; }
    if (t == '<' || t == '>' || t == kLe || t == kGe) { return 7; }
    if (t == kShl || t == kShr) { return 8; }
    if (t == '+' || t == '-') { return 9; }
    if (t == '*' || t == '/' || t == '%') { return 10; }
    return 0;
}

// register parameters have no address: their values are read and written with push and pop.
// char and int values are kept sign-extended, as iLoad does for memory.
void pushRegVal(int r, int t) {
    pushReg(r);
    if (t == tChar || t == tInt) { emit(iSext, t, 0, 0); }
}

// pops the value on top into register r; the value stays on the stack
void storeReg(int r, int t) {
    if (t == tChar || t == tInt) { emit(iSext, t, 0, 0); }
    emit(iPushTop, 0, 0, 0);
    popReg(r);
}

void emitRet() {
    for (int k = 0; k < nSaved; k++) { emit(iRestoreReg, calleeRegs[k], savedOff[k], 0); }
    emit(iRet, 0, 0, 0);
}

void rv() {
    if (lv && lvReg) { pushRegVal(lvReg, ty); }
    else if (lv) { emit(iLoad, ty, 0, 0); }
    lv = 0;
}

void scaleTop(int sz) {
    if (sz > 1) {
        emit(iPushLit, sz, 0, 0);
        emit(iBin, '*', 0, 0);
    }
}

// stack: [left right] -> [left <op> right], with pointer scaling; sets ty
void arithOp(int op, int lt, int rt) {
    ty = (lt == tLong || rt == tLong) ? tLong : tInt;
    if ((op == '+' || op == '-') && lt >= 8 && rt < 8) {
        scaleTop(sizeOf(lt - 8));
        ty = lt;
    }
    else if (op == '+' && lt < 8 && rt >= 8) {
        emit(iSwap, 0, 0, 0);
        scaleTop(sizeOf(rt - 8));
        emit(iSwap, 0, 0, 0);
        ty = rt;
    }
    else if (op == '-' && lt >= 8 && rt >= 8) {
        emit(iBin, '-', 0, 0);
        emit(iPushLit, sizeOf(lt - 8), 0, 0);
        emit(iBin, '/', 0, 0);
        ty = tLong;
        return;
    }
    emit(iBin, op, 0, 0);
    if (op == '<' || op == '>' || op == kLe || op == kGe || op == kEq || op == kNe) ty = tInt;
}

// System V call: args pushed left to right; the IR call op pops them into registers
void call(int id) {
    int n = 0, rt;
    if (id < 0) { fatal("call to undeclared function"); }
    if (symKind[id] != sFunc) { fatal("not a function"); }
    rt = symType[id];
    next();
    while (tok != ')') {
        expr();
        rv();
        n++;
        if (tok == ',') { next(); }
        else break;
    }
    expect(')');
    if (n > ARG_REGS_MAX) { fatal("too many arguments"); }
    emit(iCall, id, n, rt);
    ty = rt;
    lv = 0;
}

void primary() {
    int id, n, i, direct;
    if (tok == kNum) {
        emit(iPushLit, tokVal, 0, 0);
        ty = tInt; lv = 0;
        next();
    } else if (tok == kStr) {
        if (strPoolLen + tokLen >= STR_POOL_MAX) fatal("string literals too large");
        n = newLbl();
        emit(iAddrStr, n, strPoolLen, tokLen);
        for (i = 0; i < tokLen; i++) strPool[strPoolLen++] = strBuf[i];
        ty = tChar + 8; lv = 0;
        next();
    } else if (tok == kSizeof) {
        next();
        expect('(');
        n = sizeOf(stars(baseType()));
        expect(')');
        emit(iPushLit, n, 0, 0);
        ty = tLong; lv = 0;
    } else if (tok == kId) {
        direct = addrOf;
        addrOf = 0;
        id = lookup(tokName);
        next();
        if (tok == '(') { call(id); }
        else if (id < 0) { fatal("undefined identifier"); }
        else if (symKind[id] == sEnum) {
            emit(iPushLit, symVal[id], 0, 0);
            ty = tInt; lv = 0;
        } else if (symKind[id] == sFunc) { fatal("function used as a value"); }
        else {
            if (direct && symParam[id] && tok != '[') {
                dprintf(2, "mcc: line %d: cannot take the address of parameter %s\n", line, symName[id]);
                exit(1);
            }
            ty = symType[id];
            if (symReg[id]) {
                lvReg = symReg[id];
                lv = 1;
            } else {
                lvReg = 0;
                if (symKind[id] == sLocal) emit(iAddrLocal, symVal[id], 0, 0);
                else emit(iAddrGlobal, id, 0, 0);
                if (symArr[id]) {                 // an array is its own address
                    ty += 8;
                    lv = 0;
                } else { lv = 1; }
            }
        }
    } else { fatal("syntax error"); }
}

// ++/-- on an lvalue; post=1 leaves the old value on the stack
void incDec(int op, int post) {
    int t = ty, d = 1, r = lvReg;
    if (!lv) { fatal("lvalue required"); }
    if (t >= 8) { d = sizeOf(t - 8); }
    if (op == kDec) d = -d;
    if (r) {
        int k = t;
        if (k < tChar || k > tLong) { k = tLong; }   // pointers are plain 64-bit values
        emit(iIncReg, r, d, k * 4 + (post ? 2 : 1));
    } else emit(iIncMem, t, d, post ? 2 : 1);       // [addr] -> [old] or [new]
    lv = 0;
    ty = t;
}

void postfixOps() {
    int t;
    while (1) {
        if (tok == '[') {
            next();
            rv();
            t = ty;
            if (t < 8) { fatal("subscript of non-pointer"); }
            expr();
            rv();
            scaleTop(sizeOf(t - 8));
            emit(iBin, '+', 0, 0);
            expect(']');
            ty = t - 8;
            lv = 1;
            lvReg = 0;
        } else if (tok == kInc || tok == kDec) {
            t = tok;
            next();
            incDec(t, 1);
        } else { break; }
    }
}

void nextUnary(int doRv) { next(); unary(); if (doRv) rv(); }

void unary() {
    int t;
    if (tok == '-' || tok == '~') {
        t = tok;
        nextUnary(1);
        emit(t == '-' ? iNeg : iNot, 0, 0, 0);
    } else if (tok == '!') {
        nextUnary(1);
        emit(iPushLit, 0, 0, 0);
        emit(iBin, kEq, 0, 0);
        ty = tInt;
    } else if (tok == '*') {
        nextUnary(1);
        if (ty < 8) fatal("dereference of non-pointer");
        ty -= 8;
        lv = 1;
        lvReg = 0;
    } else if (tok == '&') {
        next();
        addrOf = (tok == kId);
        unary();
        addrOf = 0;
        if (!lv) { fatal("cannot take address"); }
        lv = 0;
        ty += 8;
    } else if (tok == kInc || tok == kDec) {
        t = tok;
        nextUnary(0);
        incDec(t, 0);
    } else if (tok == '(') {
        next();
        if (isType(tok)) {
            t = stars(baseType());
            expect(')');
            unary();
            rv();
            if (t == tChar || t == tInt) { emit(iSext, t, 0, 0); }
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
    int op, p, lt, rt, l1, l2, start, rstart, folded;
    long lhs, rhs;
    start = irLen;
    unary();
    while (prec(tok) >= minPrec) {
        op = tok;
        p = prec(op);
        next();
        if (op == kAnd || op == kOr) {
            // short circuit: the jump is taken as soon as the result is known
            rv();
            l1 = newLbl();
            l2 = newLbl();
            emit(op == kAnd ? iJz : iJnz, l1, 0, 0);
            binary(p + 1);
            rv();
            emit(op == kAnd ? iJz : iJnz, l1, 0, 0);
            emit(iPushLit, op == kAnd, 0, 0);
            emit(iJump, l2, 0, 0);
            emit(iLabel, l1, 0, 0);
            emit(iPushLit, op == kOr, 0, 0);
            emit(iLabel, l2, 0, 0);
            ty = tInt;
        } else {
            rv();
            lt = ty;
            rstart = irLen;
            binary(p + 1);
            rv();
            rt = ty;
            // both operands are a single iPushLit: fold them after the iBin is emitted
            folded = rstart == start + 1 && irLen == rstart + 1 && irOp[start] == iPushLit && irOp[rstart] == iPushLit;
            if (folded) {
                lhs = irA[start];
                rhs = irA[rstart];
                folded = canBeFolded(op, lhs, rhs);
            }
            arithOp(op, lt, rt);
            if (folded) {
                irLen = start;
                emit(iPushLit, foldBin(op, lhs, rhs), 0, 0);
            }
        }
    }
}

void expr() {
    int op, t, l1, l2, rt, r;
    binary(1);
    if (tok == '?') {
        next();
        rv();
        l1 = newLbl();
        l2 = newLbl();
        emit(iJz, l1, 0, 0);
        expr();
        rv();
        emit(iJump, l2, 0, 0);
        emit(iLabel, l1, 0, 0);
        expect(':');
        expr();
        rv();
        emit(iLabel, l2, 0, 0);
    } else if (tok == '=' || tok == kAddEq || tok == kSubEq) {
        op = tok;
        if (!lv) { fatal("lvalue required"); }
        t = ty;
        r = lvReg;
        next();
        if (op == '=') {
            expr();
            rv();
        } else {
            if (r) { pushRegVal(r, t); }
            else {
                emit(iPushTop, 0, 0, 0);
                emit(iLoad, t, 0, 0);            // [addr old]
            }
            expr();
            rv();
            rt = ty;
            arithOp(op == kAddEq ? '+' : '-', t, rt);
        }
        if (r) { storeReg(r, t); }
        else { emit(iStore, t, 0, 0); }
        lv = 0;
        ty = t;
    }
}

// ---------------------------------------------------------------- statements
void condJump(int target) {
    expect('(');
    expr();
    expect(')');
    rv();
    emit(iJz, target, 0, 0);
}

// array dimension: an integer literal or an enum constant (consumes the token)
int arrayDim() {
    int n, id;
    if (tok == kId) {
        id = lookup(tokName);
        if (id < 0 || symKind[id] != sEnum) fatal("array size must be a constant");
        n = symVal[id];
        next();
    } else {
        n = tokVal;
        expect(kNum);
    }
    return n;
}

void localDecl() {
    int bt = baseType(), t, id, n, sz;
    while (1) {
        t = stars(bt);
        if (tok != kId) { fatal("variable name expected"); }
        id = addSym(tokName, sLocal, t, 0);
        next();
        sz = 8;
        if (tok == '[') {
            next();
            n = arrayDim();
            expect(']');
            symArr[id] = 1;
            sz = (n * sizeOf(t) + 7) & ~7;
        }
        locOff += sz;
        symVal[id] = -locOff;
        if (tok == '=') {
            if (symArr[id]) { fatal("array initialiser not supported"); }
            next();
            emit(iAddrLocal, symVal[id], 0, 0);
            expr();
            rv();
            emit(iStore, t, 0, 0);
            emit(iDrop, 0, 0, 0);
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
        if (tok == kEof) { fatal("unexpected end of file"); }
        stmt();
    }
    next();
    nsym = save;
}

void stmt() {
    int l1, l2, l3, l4, oldBrk, oldCont, save;
    if (tok == '{') { compound(); }
    else if (isType(tok)) { localDecl(); }
    else if (tok == ';') { next(); }
    else if (tok == kIf) {
        next();
        l1 = newLbl();
        condJump(l1);
        stmt();
        if (tok == kElse) {
            next();
            l2 = newLbl();
            emit(iJump, l2, 0, 0);
            emit(iLabel, l1, 0, 0);
            stmt();
            emit(iLabel, l2, 0, 0);
        } else emit(iLabel, l1, 0, 0);
    } else if (tok == kWhile || tok == kFor) {
        save = nsym;
        l1 = newLbl(); l2 = newLbl(); l3 = newLbl(); l4 = newLbl();
        oldBrk = brkLbl; oldCont = contLbl;
        if (tok == kWhile) {
            next();
            emit(iLabel, l1, 0, 0);
            condJump(l2);
            brkLbl = l2; contLbl = l1;
            stmt();
            emit(iJump, l1, 0, 0);
        } else { // for loop
            // layout: init; l1: cond; jz l2; jmp l4; l3: step; jmp l1; l4: body; jmp l3; l2:
            next();
            expect('(');
            if (isType(tok)) { localDecl(); }
            else {
                expr();
                emit(iDrop, 0, 0, 0);
                expect(';');
            }
            emit(iLabel, l1, 0, 0);
            expr();
            rv();
            emit(iJz, l2, 0, 0);
            expect(';');
            emit(iJump, l4, 0, 0);
            emit(iLabel, l3, 0, 0);
            expr();
            emit(iDrop, 0, 0, 0);
            expect(')');
            emit(iJump, l1, 0, 0);
            emit(iLabel, l4, 0, 0);
            brkLbl = l2; contLbl = l3;
            stmt();
            emit(iJump, l3, 0, 0);
        }
        emit(iLabel, l2, 0, 0);
        brkLbl = oldBrk; contLbl = oldCont;
        nsym = save;
    } else if (tok == kReturn) {
        next();
        if (tok != ';') {
            expr();
            rv();
        } else { emit(iPushLit, 0, 0, 0); }
        expect(';');
        emitRet();
    } else if (tok == kBreak || tok == kContinue) {
        l1 = tok == kBreak ? brkLbl : contLbl;
        if (l1 == 0) { fatal("break/continue outside a loop"); }
        next();
        expect(';');
        emit(iJump, l1, 0, 0);
    } else if (tok == kGoto) {
        next();
        if (tok != kId) { fatal("goto needs a label name"); }
        emit(iJump, labelFor(tokName, 0), 0, 0);
        next();
        expect(';');
    } else if (tok == kId && labelAhead()) {
        emit(iLabel, labelFor(tokName, 1), 0, 0);
        next();
        expect(':');
        stmt();
    } else {
        expr();
        emit(iDrop, 0, 0, 0);
        expect(';');
    }
}

// ---------------------------------------------------------------- top level
void enumDecl() {
    int v = 0, id;
    next();
    expect('{');
    while (tok != '}') {
        if (tok != kId) { fatal("enumerator expected"); }
        id = addSym(tokName, sEnum, tInt, 0);
        next();
        if (tok == '=') {
            next();
            v = tokVal;
            expect(kNum);
        }
        symVal[id] = v++;
        if (tok == ',') { next(); }
    }
    next();
    expect(';');
}

// parses the parameter list after the name; emits a function if a body follows
void funcDecl(char *nm, int rt) {
    int id = lookup(nm), save, n = 0, t, i, pid, frame;
    if (id < 0 || symKind[id] != sFunc) { id = addSym(nm, sFunc, rt, 0); }
    save = nsym;
    locOff = 0;
    next();
    while (tok != ')') {
        if (tok == kEllipsis) { next(); break; }
        t = stars(baseType());
        if (tok == kId) { pid = addSym(tokName, sLocal, t, 0); next(); }
        else { pid = addSym("", sLocal, t, 0); }
        symParam[pid] = 1;
        if (tok == '[') { next(); expect(']'); symType[pid] += 8; }
        if (n < REG_PARAMS_MAX) { symReg[pid] = calleeRegs[n]; }
        else {
            locOff += 8;
            symVal[pid] = -locOff;
        }
        n++;
        if (tok == ',') { next(); }
    }
    expect(')');
    if (n > ARG_REGS_MAX) { fatal("too many parameters"); }
    if (tok == ';') {
        next();
        nsym = save;
        return;
    }
    irLen = 0;
    strPoolLen = 0;
    nLbls = 0;
    pushReg(RBP);
    emitIR(iMovAB, RBP, RSP, 0);
    frame = irLen;
    emitIR(iSubRsp, 0, 0, 0);             // frame size is patched in below, once locals are known
    nSaved = n < REG_PARAMS_MAX ? n : REG_PARAMS_MAX;
    for (i = 0; i < nSaved; i++) {        // the callee-saved registers used for parameters
        locOff += 8;
        savedOff[i] = -locOff;
        emit(iSaveReg, calleeRegs[i], savedOff[i], 0);
    }
    for (i = 0; i < n; i++) {
        if (symReg[save + i]) { emit(iMovAB, symReg[save + i], argRegs[i], 0); }
        else { emit(iParam, symVal[save + i], i, 0); }
    }
    compound();
    for (i = 0; i < nLbls; i++) {
        if (lblDefined[i] == 0) {
            dprintf(2, "mcc: undefined label %s in function %s\n", lblNames + i * TOK_NAME_MAX, nm);
            exit(1);
        }
    }
    emit(iPushLit, 0, 0, 0);               // falling off the end returns 0
    emitRet();
    irA[frame] = (locOff + 15) & ~15;
    while (optimizeFunction() > 0) {}
    emitFunction(id);
    nsym = save;
}

void topLevel() {
    int bt, t, id, n;
    char nm[TOK_NAME_MAX];
    if (tok == kEnum) { enumDecl(); return; }
    bt = baseType();
    while (1) {
        t = stars(bt);
        if (tok != kId) { fatal("name expected"); }
        strcpy(nm, tokName);
        next();
        if (tok == '(') { funcDecl(nm, t); return; }
        n = 0;
        if (tok == '[') {
            next();
            n = arrayDim();
            expect(']');
        }
        id = addSym(nm, sGlobal, t, (n > 0 ? n : 1) * sizeOf(t));
        symArr[id] = n > 0;
        if (tok == ',') { next(); }
        else break;
    }
    expect(';');
}

// compile one source file; functions and globals stay known to later files
void compileFile(char *path) {
    src = readFile(path);
    line = 1;
    next();
    while (tok != kEof) { topLevel(); }
}

void createAsmHeader() {
    printf("format ELF64 executable 3\nentry start\nsegment readable executable\n");
    printf("start:\n\tmov rdi,[rsp]\n\tlea rsi,[rsp+8]\n\tcall _main\n\tmov rdi,rax\n\tcall _exit\n");
    printf("if used _syscall\n");
    printf("_syscall:\n\tmov rax,rdi\n\tmov rdi,rsi\n\tmov rsi,rdx\n\tmov rdx,rcx\n");
    printf("\tsyscall\n\tret\n");
    printf("end if\n");
    addSym("syscall", sFunc, tLong, 0);
}

// Output goes to stdout: FASM source for a standalone Linux x86-64 executable.
int main(int argc, char **argv) {
    if (argc < 2) {
        dprintf(2, "mcc version 0.1\n");
        dprintf(2, "usage: mcc file.c > file.asm && fasm file.asm file && chmod +x file\n");
        return 1;
    }
    initSyms();
    initIrNames();
    createAsmHeader();
    compileFile(argv[1]);
    printf("postpone { segment readable writeable }\n");
    for (int i = 0; i < nsym; i++) {
        if (symKind[i] == sGlobal) {
            printf("postpone { align 8\n_%s rb %d }\n", symName[i], symVal[i]);
        }
    }
    return 0;
}
