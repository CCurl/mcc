// asm-gen.c - Assembly code generator for the MCC compiler

#include "mcc.h"

void ins(char *s) { printf("\t%s\n", s); }
char *rn(int r) { return regName[r]; }
char *sizeName(int s) { return (s == 1) ? "byte"  : (s == 4) ? "dword"  : "qword"; }
char *loadOp(int s)   { return (s == 1) ? "movsx" : (s == 4) ? "movsxd" : "mov"; }

void asmStart() {
    printf("format ELF64 executable 3\nentry start\nsegment readable executable\n");
    printf("start:\n\tmov rdi,[rsp]\n\tlea rsi,[rsp+8]\n\tcall _main\n\tmov rdi,rax\n\tcall _exit\n");
    printf("if used _syscall\n");
    printf("_syscall:\n\tmov rax,rdi\n\tmov rdi,rsi\n\tmov rsi,rdx\n\tmov rdx,rcx\n");
    printf("\tsyscall\n\tret\n");
    printf("end if\n");
    addSym("syscall", sFunc, tLong, 0);
}

void asmEnd() {
    printf("postpone { segment readable writeable }\n");
    for (int i = 0; i < nsym; i++) {
        if (symKind[i] == sGlobal) { printf("postpone { align 8\n_%s rb %d }\n", symName[i], symVal[i]); }
    }
}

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
    else if (op == iJccLit) {
        if (b == 0) { printf("\ttest rax,rax\n\tj%s L%ld\n", jccName(c, 1), a); }
        else { printf("\tcmp rax,%ld\n\tj%s L%ld\n", b, jccName(c, 1), a); }
    }
    else if (op == iMulLit) { printf("\timul rax,rax,%ld\n", b); }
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
    }
    else if (op == iXor) {
        printf("\txor %s,%s\n", rn(a), rn(b));
    }
    else if (op == iNoop) {}
}

// string data is placed at the end of the function with postpone, like the rest of its data
void emitString(long label, long off, long len) {
    printf("postpone { L%ld: db ", label);
    for (long k = 0; k < len; k++) { printf("%d,", strPool[off + k]); }
    printf("0 }\n");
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
