#include "runtime.c"
int mil(int n) { return n*1000*1000; }
void main() {
    long i = mil(1000);
    while (i) { i--; }
}
