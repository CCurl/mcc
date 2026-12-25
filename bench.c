#include "runtime.c"

int mil(int n) {
    return n*1000*1000;
}

void bench(long num) {
    while (num) { num--; }
}

void main() {
    bench(mil(1000));
}
