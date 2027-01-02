// optimizer.c - IR-to-IR optimizations for the MCC compiler. Runs on each function's IR before asm-gen.c emits it.

#include "mcc.h"

int invertCmp(int op) {    // the comparison that holds when op does not
    if (op == '<') { return kGe; }
    if (op == '>') { return kLe; }
    if (op == kLe) { return '>'; }
    if (op == kGe) { return '<'; }
    if (op == kEq) { return kNe; }
    return kEq;
}

// index of the first instruction at or after n that is not an iNoop (irLen if there is none)
int nextOp(int n) {
    while ((n < irLen) && (irOp[n] == iNoop)) { n++; }
    return n;
}

// true if op n only writes register other than r (or a frame slot), so a push of r can move past it
int leavesReg(int n, int r) {
    return (irOp[n] == iMovALit || irOp[n] == iSaveReg || irOp[n] == iRestoreReg) && irA[n] != r;
}

// an iIncMem whose pushed result is dropped right after does not need to push it
void dropIncResult(int n) {
    int j = nextOp(n + 1), k = nextOp(j + 1);
    if (irC[n] != 0 && j < irLen && irOp[j] == iPushReg &&
          irA[j] == incResultReg(irC[n]) && k < irLen && irOp[k] == iDrop) {
        irC[n] = 0;
        irOp[j] = irOp[k] = iNoop;
    }
}

int optNote(char *formatString, int ln) {
    printf(formatString, ln);
    return 1;
}

// IR-to-IR optimizations; runs on one function's IR before it is emitted
int optimizeFunction() {
    int isOptimized = 0, i = 0, n = 0, j;
    while (i < irLen) {
        n = nextOp(i + 1);
        if (n >= irLen) { i++; continue; }
        if ((irOp[i] == iRet || irOp[i] == iJump) && irOp[n] != iLabel) {
            // nothing can reach the code after an unconditional exit up to the next label
            isOptimized = optNote("; unreachable code after %d ->noop\n", i);
            for (j = n; j < irLen && irOp[j] != iLabel; j++) { irOp[j] = iNoop; }
        } else if ((irOp[i] == iPushReg) && (irOp[n] == iPopReg)) {
            if (irA[i] == irA[n]) {
                isOptimized = optNote("; push/pop ->noop at %d\n", i);
                irOp[i] = irOp[n] = iNoop;
            } else {
                isOptimized = optNote("; push/pop ->mov at %d\n", i);
                setIR(i, iMovAB, irA[n], irA[i], irC[i]);
                irOp[n] = iNoop;
            }
        } else if (irOp[i] == iPushReg && leavesReg(n, irA[i])) {
            j = n;
            while (j < irLen && leavesReg(j, irA[i])) { j = nextOp(j + 1); }
            if (j < irLen && irOp[j] == iPopReg && irA[j] == irA[i]) {
                isOptimized = optNote("; push/pop around moves and saves ->noop at %d\n", i);
                irOp[i] = irOp[j] = iNoop;
            }
        } else if (irOp[i] == iMovAB && irA[i] == RAX && (irOp[n] == iJz || irOp[n] == iJnz) && irB[n] == RAX) {
            isOptimized = optNote("; movAB/jz -> test source register at %d\n", i);
            irB[n] = irB[i];
            irOp[i] = iNoop;
        } else if (irOp[i] == iPushLit && irOp[n] == iPopReg) {
            isOptimized = optNote("; pushLit/popReg -> movALit at %d\n", i);
            setIR(i, iMovALit, irA[n], irA[i], irC[i]);
            irOp[n] = iNoop;
        } else if ((irOp[i] == iPushReg || irOp[i] == iPushLit) && irOp[n] == iDrop) {
            isOptimized = optNote("; dropping the value pushed at %d\n", i);
            irOp[i] = irOp[n] = iNoop;
        } else if (irOp[i] == iAddrLocal && irOp[n] == iLoad) {
            // iPushLocal only loads rax, so the value is the same whatever follows the iLoad
            isOptimized = optNote("; addrLocal/load -> pushLocal at %d\n", i);
            irB[i] = irA[n];
            irOp[i] = iPushLocal;
            irOp[n] = iNoop;
        } else if (irOp[i] == iAddrLocal && irOp[n] == iIncMem) {
            // the increment goes straight to the local
            dropIncResult(n);
            isOptimized = optNote("; addrLocal/incMem -> incLocal at %d\n", i);
            setIR(i, iIncLocal, irA[i], irB[n], irA[n] * 4 + irC[n]);
            irOp[n] = iNoop;
        } else if (irOp[i] == iAddrGlobal && irOp[n] == iLoad) {
            isOptimized = optNote("; addrGlobal/load -> loadGlobal at %d\n", i);
            irB[i] = irA[n];
            irOp[i] = iLoadGlobal;
            irOp[n] = iNoop;
        } else if (irOp[i] == iAddrGlobal && irOp[n] == iIncMem) {
            dropIncResult(n);
            isOptimized = optNote("; addrGlobal/incMem -> incGlobal at %d\n", i);
            setIR(i, iIncGlobal, irA[i], irB[n], irA[n] * 4 + irC[n]);
            irOp[n] = iNoop;
        } else if (irOp[i] == iBin && (irA[i] == '<' || irA[i] == '>' || irA[i] == kLe || irA[i] == kGe || irA[i] == kEq || irA[i] == kNe) && (irOp[n] == iJz || irOp[n] == iJnz) && irB[n] == RAX) {
            // the flags from cmp go straight to the jump; the 0/1 result is not needed
            isOptimized = optNote("; compare/jump -> jcc at %d\n", i);
            setIR(i, iJcc, irA[n], irA[i], irOp[n] == iJnz);
            irOp[n] = iNoop;
        } else if (irOp[i] == iMovALit && irA[i] == RCX && irOp[n] == iJcc && BTWi(irB[i], -INT32_MAX, INT32_MAX)) {
            // cmp rax,imm replaces mov rcx,imm + cmp rax,rcx; the operator is read before irB is overwritten
            isOptimized = optNote("; movALit rcx/jcc -> jccLit at %d\n", i);
            int cmpOp = irB[n];
            irB[n] = irB[i];
            irC[n] = irC[n] ? cmpOp : invertCmp(cmpOp);
            irOp[n] = iJccLit;
            irOp[i] = iNoop;
        } else if (irOp[i] == iMovALit && irA[i] == RCX && irOp[n] == iBin && irA[n] == '*' && BTWi(irB[i], -INT32_MAX, INT32_MAX)) {
            // imul rax,rax,imm replaces mov rcx,imm + imul rax,rcx; rcx is scratch, so its value is not needed
            isOptimized = optNote("; movALit rcx/imul -> mulLit at %d\n", i);
            irOp[n] = iMulLit;
            irB[n] = irB[i];
            irOp[i] = iNoop;
        } else if (irOp[i] == iIncReg && irC[i] % 4 != 0 && irOp[n] == iDrop) {
            isOptimized = optNote("; dropping the value of iIncReg at %d\n", i);
            irC[i] -= irC[i] % 4;
            irOp[n] = iNoop;
        } else if (irOp[i] == iIncMem && (irC[i] == 1 || irC[i] == 2) && irOp[n] == iPushReg && irA[n] == incResultReg(irC[i])) {
            j = nextOp(n + 1);
            if (j < irLen && irOp[j] == iDrop) {
                isOptimized = optNote("; dropping the value of iIncMem at %d\n", i);
                irC[i] = 0;
                irOp[n] = irOp[j] = iNoop;
            }
        }
        i++;
    }
    return isOptimized;
}
