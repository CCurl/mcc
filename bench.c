#include "runtime.c"

int mil(int n) {
    return n*1000*1000;
}

void bench(long num) {
    while (num) { num--; }
}

int main() {
    long start, end;
    start = timer();
    bench(mil(1000));
    end = timer();
    printf("Elapsed time: %ld ms\n", end-start);
    return 0;
}
