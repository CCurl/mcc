// optimizer.c - IR-to-IR optimizations for the MCC compiler. Runs on each function's IR before asm-gen.c emits it.

#include "mcc.h"

int optimizeFired;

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
    return (irOp[n] == iMovALit || irOp[n] == iMovAB || irOp[n] == iSaveReg || irOp[n] == iRestoreReg) && irA[n] != r;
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

void optNote(char *formatString, int ln) {
    printf(formatString, ln);
    optimizeFired = 1;
}

// Each rule below rewrites the IR at i (with n the next non-noop op) and returns 1 if it fired.
// optimizeFunction re-checks i after any rule fires, so a rule must always make progress.

int ruleUnreachable(int i, int n) {
    if ((irOp[i] == iRet || irOp[i] == iJump) && irOp[n] != iLabel) {
        // nothing can reach the code after an unconditional exit up to the next label
        optNote("; unreachable code after %d ->noop\n", i);
        for (int j = n; j < irLen && irOp[j] != iLabel; j++) { irOp[j] = iNoop; }
        return 1;
    }
    return 0;
}

int rulePushPopPair(int i, int n) {
    if ((irOp[i] == iPushReg) && (irOp[n] == iPopReg)) {
        if (irA[i] == irA[n]) {
            optNote("; push/pop ->noop at %d\n", i);
            irOp[i] = irOp[n] = iNoop;
        } else {
            optNote("; push/pop ->mov at %d\n", i);
            setIR(i, iMovAB, irA[n], irA[i], irC[i]);
            irOp[n] = iNoop;
        }
        return 1;
    }
    return 0;
}

int rulePushPopAroundMoves(int i, int n) {
    if (irOp[i] == iPushReg && leavesReg(n, irA[i])) {
        int j = n;
        while (leavesReg(j, irA[i])) { j = nextOp(j + 1); }
        if (irOp[j] == iPopReg && irA[j] == irA[i]) {
            optNote("; push/pop around moves and saves ->noop at %d\n", i);
            irOp[i] = irOp[j] = iNoop;
            return 1;
        }
    }
    return 0;
}

int ruleMovAbJz(int i, int n) {
    if (irOp[i] == iMovAB && irA[i] == RAX && (irOp[n] == iJz || irOp[n] == iJnz) && irB[n] == RAX) {
        optNote("; movAB/jz -> test source register at %d\n", i);
        irB[n] = irB[i];
        irOp[i] = iNoop;
        return 1;
    }
    return 0;
}

int rulePushLitPopReg(int i, int n) {
    if (irOp[i] == iPushLit && irOp[n] == iPopReg) {
        optNote("; pushLit/popReg -> movALit at %d\n", i);
        setIR(i, iMovALit, irA[n], irA[i], irC[i]);
        irOp[n] = iNoop;
        return 1;
    }
    return 0;
}

int rulePushDrop(int i, int n) {
    if ((irOp[i] == iPushReg || irOp[i] == iPushLit) && irOp[n] == iDrop) {
        optNote("; dropping the value pushed at %d\n", i);
        irOp[i] = irOp[n] = iNoop;
        return 1;
    }
    return 0;
}

int ruleAddrLocalLoad(int i, int n) {
    if (irOp[i] == iAddrLocal && irOp[n] == iLoad) {
        // iPushLocal only loads rax, so the value is the same whatever follows the iLoad
        optNote("; addrLocal/load -> pushLocal at %d\n", i);
        irB[i] = irA[n];
        irOp[i] = iPushLocal;
        irOp[n] = iNoop;
        return 1;
    }
    return 0;
}

int ruleAddrLocalIncMem(int i, int n) {
    if (irOp[i] == iAddrLocal && irOp[n] == iIncMem) {
        // the increment goes straight to the local
        dropIncResult(n);
        optNote("; addrLocal/incMem -> incLocal at %d\n", i);
        setIR(i, iIncLocal, irA[i], irB[n], irA[n] * 4 + irC[n]);
        irOp[n] = iNoop;
        return 1;
    }
    return 0;
}

int ruleAddrGlobalLoad(int i, int n) {
    if (irOp[i] == iAddrGlobal && irOp[n] == iLoad) {
        optNote("; addrGlobal/load -> loadGlobal at %d\n", i);
        irB[i] = irA[n];
        irOp[i] = iLoadGlobal;
        irOp[n] = iNoop;
        return 1;
    }
    return 0;
}

int ruleAddrGlobalIncMem(int i, int n) {
    if (irOp[i] == iAddrGlobal && irOp[n] == iIncMem) {
        dropIncResult(n);
        optNote("; addrGlobal/incMem -> incGlobal at %d\n", i);
        setIR(i, iIncGlobal, irA[i], irB[n], irA[n] * 4 + irC[n]);
        irOp[n] = iNoop;
        return 1;
    }
    return 0;
}

int ruleCompareJump(int i, int n) {
    if (irOp[i] == iBin && (irA[i] == '<' || irA[i] == '>' || irA[i] == kLe || irA[i] == kGe || irA[i] == kEq || irA[i] == kNe) && (irOp[n] == iJz || irOp[n] == iJnz) && irB[n] == RAX) {
        // the flags from cmp go straight to the jump; the 0/1 result is not needed
        optNote("; compare/jump -> jcc at %d\n", i);
        setIR(i, iJcc, irA[n], irA[i], irOp[n] == iJnz);
        irOp[n] = iNoop;
        return 1;
    }
    return 0;
}

int ruleLitRcxJcc(int i, int n) {
    if (irOp[i] == iMovALit && irA[i] == RCX && irOp[n] == iJcc && BTWi(irB[i], -INT32_MAX, INT32_MAX)) {
        // cmp rax,imm replaces mov rcx,imm + cmp rax,rcx; the operator is read before irB is overwritten
        optNote("; movALit rcx/jcc -> jccLit at %d\n", i);
        int cmpOp = irB[n];
        irB[n] = irB[i];
        irC[n] = irC[n] ? cmpOp : invertCmp(cmpOp);
        irOp[n] = iJccLit;
        irOp[i] = iNoop;
        return 1;
    }
    return 0;
}

int ruleXorRcxJcc(int i, int n) {
    if (irOp[i] == iXor && irA[i] == RCX && irB[i] == RCX && irOp[n] == iJcc) {
        // xor rcx,rcx + cmp rax,rcx is a compare with 0, which becomes test rax,rax
        optNote("; xor rcx/jcc -> test at %d\n", i);
        int cmpOp = irB[n];
        irB[n] = 0;
        irC[n] = irC[n] ? cmpOp : invertCmp(cmpOp);
        irOp[n] = iJccLit;
        irOp[i] = iNoop;
        return 1;
    }
    return 0;
}

int ruleLitRcxImul(int i, int n) {
    if (irOp[i] == iMovALit && irA[i] == RCX && irOp[n] == iBin && irA[n] == '*' && BTWi(irB[i], -INT32_MAX, INT32_MAX)) {
        // imul rax,rax,imm replaces mov rcx,imm + imul rax,rcx; rcx is scratch, so its value is not needed
        optNote("; movALit rcx/imul -> mulLit at %d\n", i);
        irOp[n] = iMulLit;
        irB[n] = irB[i];
        irOp[i] = iNoop;
        return 1;
    }
    return 0;
}

int ruleIncRegDrop(int i, int n) {
    if (irOp[i] == iIncReg && irC[i] % 4 != 0 && irOp[n] == iDrop) {
        optNote("; dropping the value of iIncReg at %d\n", i);
        irC[i] -= irC[i] % 4;
        irOp[n] = iNoop;
        return 1;
    }
    return 0;
}

int ruleIncMemDrop(int i, int n) {
    int j = nextOp(n + 1);
    if (irOp[i] == iIncMem && (irC[i] == 1 || irC[i] == 2)
            && irOp[n] == iPushReg && irA[n] == incResultReg(irC[i])) {
        if (j < irLen && irOp[j] == iDrop) {
            optNote("; dropping the value of iIncMem at %d\n", i);
            irC[i] = 0;
            irOp[n] = irOp[j] = iNoop;
            return 1;
        }
    }
    return 0;
}

int rulePushLitRestorePop(int i) {
    if (irOp[i] == iPushLit) {
        int j = i + 1;
        while (irOp[j] == iRestoreReg || irOp[j] == iMovALit
            || irOp[j] == iNoop || irOp[j] == iXor) { j++; }
        if (irOp[j] == iPopReg) {
            optNote("; pushLit/restoreReg/popReg -> movALit at %d\n", i);
            irOp[j] = iMovALit;
            // irA[j] is already the reg
            irB[j] = irA[i]; // the literal value
            irOp[i] = iNoop;
            return 1;
        }
    }
    return 0;
}

int rulePushXorPop(int i, int n) {
    if (irOp[i] == iPushReg && irOp[n] == iXor) {
        int j = nextOp(n + 1);
        if (irOp[j] == iPopReg) {
            optNote("; push/xor/pop -> movAB at %d\n", i);
            irOp[i] = iMovAB;
            irB[i] = irA[i]; // iMovAB: irB = source register
            irA[i] = irA[j]; // iMovAB: irA = target register
            irOp[j] = iNoop;
            return 1;
        }
    }
    return 0;
}

int ruleMovLitZeroXor(int i) {
    if (irOp[i] == iMovALit && irB[i] == 0) {
        optNote("; movALit to 0 -> xor at %d\n", i);
        irOp[i] = iXor;
        irB[i] = irA[i]; // xor reg, reg to zero it
        return 1;
    }
    return 0;
}

// IR-to-IR optimizations; runs on one function's IR before it is emitted
int optimizeFunction() {
    int i = -1, n;
    optimizeFired = 0;
    while (i < irLen) {
        ++i;
        n = nextOp(i + 1);
        if (n >= irLen) { break; }
        if (ruleUnreachable(i, n)) { continue; }
        if (rulePushPopPair(i, n)) { continue; }
        if (rulePushPopAroundMoves(i, n)) { continue; }
        if (ruleMovAbJz(i, n)) { continue; }
        if (rulePushLitPopReg(i, n)) { continue; }
        if (rulePushDrop(i, n)) { continue; }
        if (ruleAddrLocalLoad(i, n)) { continue; }
        if (ruleAddrLocalIncMem(i, n)) { continue; }
        if (ruleAddrGlobalLoad(i, n)) { continue; }
        if (ruleAddrGlobalIncMem(i, n)) { continue; }
        if (ruleCompareJump(i, n)) { continue; }
        if (ruleLitRcxJcc(i, n)) { continue; }
        if (ruleXorRcxJcc(i, n)) { continue; }
        if (ruleLitRcxImul(i, n)) { continue; }
        if (ruleIncRegDrop(i, n)) { continue; }
        if (ruleIncMemDrop(i, n)) { continue; }
        if (rulePushLitRestorePop(i)) { continue; }
        if (ruleMovLitZeroXor(i)) { continue; }
        if (rulePushXorPop(i, n)) { continue; }
    }
    return optimizeFired;
}
