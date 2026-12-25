#include "runtime.c"

int mil(int n) { return n*1000*1000; }

void run(long i) { while (i) { i--; } }

void main() { run(mil(1000)); }
