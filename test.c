// test.c - unit tests for mcc. They only use the mcc subset, so the same file is compiled by mcc
// itself (make test) and, as a check on the expected values, by gcc: gcc -w -o t test.c
#include "runtime.c"
int printf(char *fmt, ...);
int strcmp(char *a, char *b);

int checks, failures;

void check(long got, long want, char *what) {
    checks++;
    if (got != want) {
        failures++;
        printf("FAIL %s: got %ld, want %ld\n", what, got, want);
    }
}

void checkStr(char *got, char *want, char *what) {
    checks++;
    if (strcmp(got, want) != 0) {
        failures++;
        printf("FAIL %s: got \"%s\", want \"%s\"\n", what, got, want);
    }
}

// ---------------------------------------------------------------- globals and helpers

enum { A = 3, B, C = 10, D };
int egarr[D];

int gi;
char gc;
long gl;
enum { GARR_LEN = 8, GBUF_LEN = 16, GLARR_LEN = 4 };
int garr[GARR_LEN];
char gbuf[GBUF_LEN];
long glarr[GLARR_LEN];
int *gp;
int counter;

int add(int a, int b) { return a + b; }
int inc() { counter++; return 1; }
int noArgs() { return 42; }
int len(char *s) { int n = 0; while (s[n]) { n++; } return n; }
int getGi() { return gi; }
void setGi(int v) { gi = v; }
void swap(int *a, int *b) { int t = *a; *a = *b; *b = t; }
int *at(int *a, int i) { return a + i; }
long mul(long a, long b) { return a * b; }
char nextChar(char c) { return c + 1; }
char *pick(char *a, char *b, int first) { return first ? a : b; }
int sum6(int a, int b, int c, int d, int e, int f) { return a + 10 * b + 100 * c + 1000 * d + 10000 * e + 100000 * f; }
int mix(char c, long l, int *p, char *s, int i, long m) { return c + l + *p + s[0] + i + m; }
int fact(int n) { if (n <= 1) { return 1; } return n * fact(n - 1); }
int fib(int n) { if (n < 2) { return n; } return fib(n - 1) + fib(n - 2); }
int depth(int n) { if (n == 0) { return 0; } return 1 + depth(n - 1); }
int isEven(int n);
int isOdd(int n) { if (n == 0) { return 0; } return isEven(n - 1); }
int isEven(int n) { if (n == 0) { return 1; } return isOdd(n - 1); }

// the six relations, once as values and once as conditions; both must give the same mask
int relValue(int a, int b) { return (a < b) + 2 * (a > b) + 4 * (a <= b) + 8 * (a >= b) + 16 * (a == b) + 32 * (a != b); }
int relIf(int a, int b) {
    int r = 0;
    if (a < b) { r += 1; }
    if (a > b) { r += 2; }
    if (a <= b) { r += 4; }
    if (a >= b) { r += 8; }
    if (a == b) { r += 16; }
    if (a != b) { r += 32; }
    return r;
}

// ---------------------------------------------------------------- tests

void testLiterals() {
    char eloc[B];
    eloc[B - 1] = 7;
    check(eloc[B - 1], 7, "enum-sized local array");
    egarr[D - 1] = 5;
    check(egarr[D - 1], 5, "enum-sized global array");
    check(42, 42, "decimal");
    check(0x1F, 31, "hex");
    check(0xff, 255, "hex lower case");
    check('a', 97, "char literal");
    check('\n', 10, "newline");
    check('\t', 9, "tab");
    check('\r', 13, "carriage return");
    check('\0', 0, "nul");
    check('\\', 92, "backslash");
    check('\'', 39, "single quote");
    check('"', 34, "double quote");
    check(sizeof(char), 1, "sizeof char");
    check(sizeof(int), 8, "sizeof int");
    check(sizeof(long), 8, "sizeof long");
    check(sizeof(char *), 8, "sizeof char *");
    check(sizeof(int **), 8, "sizeof int **");
    check(sizeof(void *), 8, "sizeof void *");
    check(A, 3, "enum first");
    check(B, 4, "enum next");
    check(C, 10, "enum explicit");
    check(D, 11, "enum after explicit");
    check(A + B, 7, "enum arithmetic");
}

void testStrings() {
    char buf[16];
    int i;
    check(len("hello"), 5, "length");
    check(len(""), 0, "empty string");
    check(len("a\tb\n"), 4, "escapes count as one char");
    check(len("\\"), 1, "escaped backslash");
    check(len("quote\"d"), 7, "escaped quote");
    check("abc"[1], 'b', "index a literal");
    check("A\0B"[2], 'B', "nul inside a literal");
    check("tab\there"[3], 9, "tab inside a literal");
    checkStr("same", "same", "strcmp equal");
    check(strcmp("abc", "abd") < 0, 1, "strcmp less");
    check(strcmp("b", "a") > 0, 1, "strcmp greater");
    for (i = 0; i < 5; i++) { buf[i] = "hello"[i]; }
    buf[5] = 0;
    checkStr(buf, "hello", "copy a string");
    buf[0] = 'J';
    checkStr(buf, "Jello", "modify a char");
}

void testArithmetic() {
    check(2 + 3 * 4, 14, "precedence * over +");
    check((2 + 3) * 4, 20, "parentheses");
    check(10 - 3 - 2, 5, "left associative -");
    check(100 / 7, 14, "division");
    check(100 % 7, 2, "modulo");
    check(-100 / 7, -14, "division truncates toward zero");
    check(-100 % 7, -2, "modulo sign follows dividend");
    check(100 / -7, -14, "division by negative");
    check(7 % -3, 1, "modulo by negative");
    check(1 << 10, 1024, "shift left");
    check(1024 >> 3, 128, "shift right");
    check(-16 >> 2, -4, "arithmetic shift right");
    check(0xF0 & 0x3C, 0x30, "and");
    check(0xF0 | 0x0F, 255, "or");
    check(0xF0 ^ 0xFF, 15, "xor");
    check(~0, -1, "not 0");
    check(~5, -6, "not 5");
    check(-(-5), 5, "double negation");
    check(!0, 1, "not zero");
    check(!7, 0, "not nonzero");
    check(!!7, 1, "double not");
    check(2 * 3 + 4 * 5, 26, "two products");
    check(7 - 2 * 3, 1, "mixed");
    check(1 + 2 << 3, 24, "+ binds tighter than <<");
    check(1 < 2 == 1, 1, "< binds tighter than ==");
    check(6 & 3 == 3, 0, "== binds tighter than &");
    check(5 | 2 ^ 1 & 3, 7, "& then ^ then |");
    check((2 + 3) * (4 - 1) - 20 / 4 % 3, 13, "mixed folding");
    check(1000000 * 1000, 1000000000, "large product");
}

// the same operations on variables, constants on the right, and constants on the left
void testOperators() {
    int x = 17, y = 5, z = -17;
    check(x + y, 22, "var + var");
    check(x - y, 12, "var - var");
    check(x * y, 85, "var * var");
    check(x / y, 3, "var / var");
    check(x % y, 2, "var % var");
    check(z / y, -3, "negative / var");
    check(z % y, -2, "negative % var");
    check(x & y, 1, "var & var");
    check(x | y, 21, "var | var");
    check(x ^ y, 20, "var ^ var");
    check(x << 2, 68, "var << const");
    check(x >> 2, 4, "var >> const");
    check(z >> 2, -5, "negative >> const");
    check(1 << y, 32, "const << var");
    check(1000 >> y, 31, "const >> var");
    check(x + 5, 22, "var + const");
    check(x - 5, 12, "var - const");
    check(x & 3, 1, "var & const");
    check(x | 64, 81, "var | const");
    check(x ^ 1, 16, "var ^ const");
    check(x / 5, 3, "var / const");
    check(x % 5, 2, "var % const");
    check(x * 3, 51, "var * 3");
    check(100 - x, 83, "const - var");
    check(100 / y, 20, "const / var");
    check(100 % y, 0, "const % var");
    check(x * 1, 17, "var * 1");
    check(x * 2, 34, "var * 2");
    check(x * 8, 136, "var * 8");
    check(x * 0, 0, "var * 0");
    check(x * -1, -17, "var * -1");
    check(x * 1024, 17408, "var * 1024");
    check(-x, -17, "unary minus");
    check(~x, -18, "unary not");
    check(!x, 0, "logical not");
    check(!(x - 17), 1, "logical not of zero");
}

void testFolding() {
    int a = 12, b = 5;
    check(12 + 5, a + b, "fold +");
    check(12 - 5, a - b, "fold -");
    check(12 * 5, a * b, "fold *");
    check(12 / 5, a / b, "fold /");
    check(12 % 5, a % b, "fold %");
    check(12 & 5, a & b, "fold &");
    check(12 | 5, a | b, "fold |");
    check(12 ^ 5, a ^ b, "fold ^");
    check(12 << 5, a << b, "fold <<");
    check(12 >> 2, a >> 2, "fold >>");
    check(12 < 5, a < b, "fold <");
    check(12 > 5, a > b, "fold >");
    check(12 <= 5, a <= b, "fold <=");
    check(12 >= 5, a >= b, "fold >=");
    check(12 == 5, a == b, "fold ==");
    check(12 != 5, a != b, "fold !=");
    check(-12, -a, "fold unary -");
    check(~12, ~a, "fold ~");
    check(!12, !a, "fold !");
    check(-5 / 2, -2, "fold negative /");
    check(-5 % 2, -1, "fold negative %");
    check(7 >> 1, 3, "fold >> of odd");
    check(3 * 4 + 5 * 6, 42, "fold nested");
    check(sizeof(int) * 4 + 1, 33, "fold sizeof");
}

void testComparisons() {
    check(relValue(1, 2), 37, "relations 1 < 2");
    check(relValue(2, 1), 42, "relations 2 > 1");
    check(relValue(3, 3), 28, "relations 3 == 3");
    check(relValue(-1, 1), 37, "relations -1 < 1");
    check(relValue(1, -1), 42, "relations 1 > -1");
    check(relValue(0, 0), 28, "relations 0 == 0");
    check(relIf(1, 2), 37, "if relations 1 < 2");
    check(relIf(2, 1), 42, "if relations 2 > 1");
    check(relIf(3, 3), 28, "if relations 3 == 3");
    check(relIf(-1, 1), 37, "if relations -1 < 1");
    check(relIf(1, -1), 42, "if relations 1 > -1");
    check(relIf(0, 0), 28, "if relations 0 == 0");
    {
        long big = 3000000;
        long small = -3000000;
        char c = -3;
        int i = 7;
        check(big > small, 1, "long compare");
        check(big * 1000 > big, 1, "long compare of large values");
        check(c < 0, 1, "negative char < 0");
        check(c < i, 1, "char < int");
        check(c == -3, 1, "char == const");
        check(small < c, 1, "long < char");
    }
    {
        int a[4];
        int *p = a;
        int *q = a + 3;
        int *n = 0;
        check(p < q, 1, "pointer <");
        check(q > p, 1, "pointer >");
        check(p == a, 1, "pointer ==");
        check(p != q, 1, "pointer !=");
        check(n == 0, 1, "null pointer");
        check(!n, 1, "not null pointer");
        check(!p, 0, "not valid pointer");
    }
}

void testLogic() {
    int a = 3, b = 0, c = 9;
    check(3 && 4, 1, "and of constants");
    check(0 || 5, 1, "or of constants");
    check(0 && 5, 0, "false and");
    check(a && c, 1, "var && var");
    check(a && b, 0, "var && zero");
    check(b || c, 1, "zero || var");
    check(b || b, 0, "zero || zero");
    check(a < c && c < 10, 1, "chained comparison and");
    check(a > c || c == 9, 1, "comparison or");
    check(a > c || c > 100, 0, "both false");
    check(!(a < c) || b, 0, "not and or");
    counter = 0;
    if (0 && inc()) { counter += 100; }
    check(counter, 0, "&& skips right when left is false");
    if (1 || inc()) { counter += 0; }
    check(counter, 0, "|| skips right when left is true");
    if (1 && inc()) { counter += 0; }
    check(counter, 1, "&& evaluates right when left is true");
    if (0 || inc()) { counter += 0; }
    check(counter, 2, "|| evaluates right when left is false");
    if (a < c && inc() && c > 100) { counter += 100; }
    check(counter, 3, "three-way and");
    if (a > 0 && c > 0 && b == 0) { counter = 50; }
    check(counter, 50, "three-way and in a condition");
    if (a == 3 || b == 3 || c == 3) { counter = 60; }
    check(counter, 60, "three-way or in a condition");
}

void testTernary() {
    int x = 5, a = 2, b = 8;
    check(1 ? 10 : 20, 10, "true branch");
    check(0 ? 10 : 20, 20, "false branch");
    check(a < b ? a : b, 2, "min");
    check(a > b ? a : b, 8, "max");
    check(x < 3 ? 1 : x < 6 ? 2 : 3, 2, "nested ternary");
    check(x > 9 ? 1 : x > 7 ? 2 : 3, 3, "nested ternary, last");
    counter = 0;
    x = 1 ? 7 : inc();
    check(counter, 0, "only one branch runs");
    x = 0 ? inc() : 8;
    check(x, 8, "value of the chosen branch");
    check((x == 8 ? 100 : 200) + 1, 101, "ternary as operand");
}

void testAssignment() {
    int i = 5, j;
    char c = 'a';
    long l = 1;
    int k;
    i = 7;
    check(i, 7, "assign");
    i += 3;
    check(i, 10, "+=");
    i -= 4;
    check(i, 6, "-=");
    i = j = 9;
    check(i + j, 18, "chained assignment");
    check((i = 3) + 1, 4, "assignment as an expression");
    i = 5;
    check(i++, 5, "post-increment value");
    check(i, 6, "post-increment effect");
    check(++i, 7, "pre-increment value");
    check(i--, 7, "post-decrement value");
    check(i, 6, "post-decrement effect");
    check(--i, 5, "pre-decrement value");
    i = 7;
    i += i;
    check(i, 14, "x += x");
    i -= i;
    check(i, 0, "x -= x");
    i = 4;
    i = i + 1;
    check(i, 5, "x = x + 1");
    i = 1 + i;
    check(i, 6, "x = 1 + x");
    i = i * i;
    check(i, 36, "x = x * x");
    c += 1;
    check(c, 'b', "char +=");
    c = 127;
    c++;
    check(c, -128, "char wraps");
    c = 127;
    check(++c, -128, "char pre-increment value wraps");
    c = 127;
    check(c++, 127, "char post-increment value");
    check(c, -128, "char post-increment stores");
    c = -128;
    check(--c, 127, "char pre-decrement value wraps");
    c = 200;
    check(c, -56, "char holds 8 bits, signed");
    k = c;
    check(k, -56, "char widens with its sign");
    for (k = 0; k < 40; k++) { l += l; }
    check(l >> 30, 1024, "long holds 64 bits");
    check(l / 1000000, 1099511, "long division");
    l += 5;
    l -= 3;
    check(l - (l >> 1 << 1), 0, "long += and -=");
    l = 40;
    check(l++, 40, "long post-increment value");
    check(l, 41, "long post-increment stores");
    check(++l, 42, "long pre-increment value");
    check(--l, 41, "long pre-decrement value");
}

void testTypes() {
    char c = 100;
    int i = 2000000000;
    long l = 3;
    long w;
    check(c * l, 300, "char * long");
    check(i / 1000000, 2000, "large int");
    w = i;
    w = w + w;
    check(w / 1000000, 4000, "int widened to long");
    check((char)300, 44, "cast to char");
    check((char)200, -56, "cast to char, negative");
    check((int)'x', 120, "cast to int");
    check((long)i * 3 / 1000000, 6000, "cast to long");
    check(i + c > c, 1, "mixed compare");
    gl = 1;
    gl = gl * 100000;
    gl = gl * 100000;
    check(gl / 1000000, 10000, "global long");
    gc = 'x';
    gc += 2;
    check(gc, 'z', "global char");
}

void testPointers() {
    int a[5];
    int i, x = 5, y = 7;
    int *p, *q, **pp, *px = &x;
    char *s = "hello";
    long la[3];
    long *lp;
    void *v;
    for (i = 0; i < 5; i++) { a[i] = i * 10; }
    p = a;
    check(*p, 0, "deref");
    check(*(p + 2), 20, "pointer + int");
    check(p[3], 30, "subscript");
    p++;
    check(*p, 10, "pointer ++");
    p += 2;
    check(*p, 30, "pointer +=");
    p -= 1;
    check(*p, 20, "pointer -=");
    check(p - a, 2, "pointer difference");
    check(&a[4] - &a[1], 3, "difference of addresses");
    check(*(a + 4), 40, "array plus int");
    check(p[-1], 10, "negative subscript");
    q = &a[3];
    check(q - p, 1, "difference");
    check(q == p + 1, 1, "pointer equality");
    *p = 99;
    check(a[2], 99, "store through a pointer");
    p[1] = 77;
    check(a[3], 77, "store through a subscript");
    *px = 6;
    check(x, 6, "address of a local");
    *px += 4;
    check(x, 10, "compound through a pointer");
    (*px)++;
    check(x, 11, "increment through a pointer");
    pp = &px;
    **pp = 50;
    check(x, 50, "pointer to pointer");
    swap(&x, &y);
    check(x * 100 + y, 750, "swap through pointers");
    check(*s, 'h', "char pointer");
    s++;
    check(*s, 'e', "char pointer ++");
    check(s[2], 'l', "char pointer subscript");
    check(*(s + 3), 'o', "char pointer + int");
    la[0] = 1; la[1] = 5; la[2] = 9;
    lp = la;
    lp++;
    check(*lp, 5, "long pointer ++");
    check(lp - la, 1, "long pointer difference");
    check(lp[1], 9, "long subscript");
    v = a;
    q = v;
    check(q[1], 10, "void pointer");
    check(*at(a, 4), 40, "pointer returned from a function");
    i = 0;
    p = a;
    *p++ = 11;
    *p++ = 12;
    check(a[0] + a[1], 23, "store through post-incremented pointer");
    check(p - a, 2, "pointer advanced by the stores");
}

void testArrays() {
    int a[8];
    char c[8];
    long l[4];
    int i, j;
    for (i = 0; i < 8; i++) { a[i] = i * 3; c[i] = i + 60; }
    for (i = 0; i < 4; i++) { l[i] = i * 100000; }
    check(a[0], 0, "first");
    check(a[7], 21, "last");
    check(a[2 + 3], 15, "constant expression index");
    check(c[2], 62, "char array");
    check(l[3] / 100, 3000, "long array");
    j = 2;
    check(a[j], 6, "variable index");
    check(a[j + 1], 9, "expression index");
    check(a[j * 2], 12, "product index");
    check(a[a[1]], 9, "array in an index");
    check(c[j], 62, "char array, variable index");
    a[j] = a[j + 1] + a[j - 1];
    check(a[2], 12, "element from elements");
    a[j] += 100;
    check(a[2], 112, "element +=");
    a[j]++;
    check(a[2], 113, "element ++");
    --a[j];
    check(a[2], 112, "element --");
    i = 0;
    a[i++] = 5;
    a[i++] = 6;
    check(i, 2, "index with side effect");
    check(a[0] + a[1], 11, "stored with side-effect index");
    c[1] = 'x';
    check(c[1], 'x', "char element store");
    l[1] = l[2] + 7;
    check(l[1], 200007, "long element store");
    garr[3] = 4;
    garr[3] += garr[3];
    check(garr[3], 8, "global array");
    for (i = 0; i < 8; i++) { garr[i] = i; }
    j = 0;
    for (i = 0; i < 8; i++) { j += garr[i]; }
    check(j, 28, "sum of a global array");
    gbuf[2] = 'q';
    check(gbuf[2], 'q', "global char array");
    glarr[1] = 5;
    glarr[1] += 6;
    check(glarr[1], 11, "global long array");
    gp = garr;
    gp += 2;
    check(*gp, 2, "global pointer");
    check(gp[3], 5, "global pointer subscript");
}

void testControl() {
    int i, j, n, found;
    int a[10];
    n = 0;
    if (1) { n = 1; }
    check(n, 1, "if");
    if (0) { n = 2; } else { n = 3; }
    check(n, 3, "else");
    if (0) { n = 4; } else if (1) { n = 5; } else { n = 6; }
    check(n, 5, "else if");
    n = 0;
    if (1) { if (0) { n = 1; } else { n = 2; } }
    check(n, 2, "else binds to the nearest if");
    i = 0;
    while (i < 10) { i++; }
    check(i, 10, "while");
    i = 0; n = 0;
    while (1) {
        i++;
        if (i < 5) { continue; }
        if (i > 8) { break; }
        n += i;
    }
    check(n, 5 + 6 + 7 + 8, "while with continue and break");
    n = 0;
    for (i = 0; i < 10; i++) { n += i; }
    check(n, 45, "for");
    n = 0;
    for (int k = 0; k < 5; k++) { n += k; }
    check(n, 10, "for with a declaration");
    n = 0;
    for (int k = 1; k <= 3; k++) { n += k * 100; }
    check(n, 600, "a second for reusing the name");
    n = 0;
    for (i = 0; i < 20; i++) {
        if (i == 3 || i == 5) { continue; }
        if (i >= 8) { break; }
        n += i;
    }
    check(n, 0 + 1 + 2 + 4 + 6 + 7, "for with continue and break");
    check(i, 8, "loop variable after break");
    n = 0;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            if (j > i) { break; }
            n++;
        }
    }
    check(n, 10, "break leaves only the inner loop");
    for (i = 0; i < 10; i++) { a[i] = i * i; }
    found = -1;
    for (i = 0; i < 10 && found < 0; i++) {
        if (a[i] > 20) { found = i; }
    }
    check(found, 5, "search with a compound condition");
    i = 0;
    while (i < 10 && a[i] != 49) { i++; }
    check(i, 7, "while with a compound condition");
    n = 0;
    for (i = 10; i > 0; i -= 3) { n++; }
    check(n, 4, "for counting down");
    n = 0;
    for (i = 0; i < 3; i++) {
        j = 0;
        while (j < 3) { n++; j++; }
    }
    check(n, 9, "while inside for");
}

void testScopes() {
    int x = 1;
    int gi = 77;
    {
        int x = 2;
        check(x, 2, "inner scope");
        {
            int x = 3;
            check(x, 3, "innermost scope");
        }
        check(x, 2, "back in the middle scope");
    }
    check(x, 1, "back in the outer scope");
    check(gi, 77, "a local hides the global");
    check(getGi(), 0, "the global is untouched");
    setGi(5);
    check(getGi(), 5, "set the global from a function");
    check(gi, 77, "the local is untouched");
    for (int x = 10; x < 12; x++) { check(x >= 10, 1, "for variable hides the outer one"); }
    check(x, 1, "outer variable after the loop");
    setGi(0);
}

void testFunctions() {
    int x = 10, i;
    char c = 'a';
    int arr[4];
    check(add(2, 3), 5, "call");
    check(noArgs(), 42, "no arguments");
    check(add(add(1, 2), add(3, 4)), 10, "nested calls");
    check(sum6(1, 2, 3, 4, 5, 6), 654321, "six arguments");
    check(sum6(1 + 1, 2 * 2, 3 - 0, add(2, 2), x - 5, 6), 2 + 40 + 300 + 4000 + 50000 + 600000, "expression arguments");
    check(mul(100000, 100000) / 1000000, 10000, "long arguments and result");
    check(nextChar('a'), 'b', "char result");
    check(nextChar(127), -128, "char result wraps");
    checkStr(pick("x", "y", 1), "x", "pointer result, first");
    checkStr(pick("x", "y", 0), "y", "pointer result, second");
    arr[0] = 100;
    check(mix(1, 2, arr, "A", 4, 5), 1 + 2 + 100 + 65 + 4 + 5, "mixed argument types");
    check(fact(10), 3628800, "recursion");
    check(fib(15), 610, "double recursion");
    check(depth(10000), 10000, "deep recursion");
    check(isEven(10), 1, "mutual recursion, even");
    check(isOdd(7), 1, "mutual recursion, odd");
    check(isOdd(8), 0, "mutual recursion, not odd");
    check(x + add(x, 1), 21, "variable + call");
    check(add(x, 1) + x, 21, "call + variable");
    check(100 - add(x, 1), 89, "constant - call");
    check(add(x, 1) - 1, 10, "call - constant");
    check(2 * add(3, 4), 14, "constant * call");
    check(add(1, 2) == 3, 1, "call == constant");
    check(add(1 < 2, 2 > 1), 2, "comparisons as arguments");
    check(x, 10, "locals survive calls");
    check(c, 'a', "char locals survive calls");
    arr[1] = 7;
    arr[2] = 8;
    check(arr[add(1, 1)], 8, "call as an index");
    i = 5;
    check(add(i++, 0), 5, "post-increment as an argument");
    check(i, 6, "post-increment effect in an argument");
    check(((1 + x) * (2 + x)) * ((3 + x) * (4 + x)), 11 * 12 * 13 * 14, "deep expression");
    check(x - (x - (x - (x - 2))), 2, "right nested subtraction");
    check(sum6(1, 1, 1, 1, 1, 1) + sum6(2, 2, 2, 2, 2, 2), 111111 * 3, "two six-argument calls");
}

// Parameters 1-3 live in callee-saved registers; the 4th is passed in memory.
int regSum(int a, int b, int c, int d) { return a + b * 10 + c * 100 + d * 1000; }

int regBump(int a, char c, int d) {
    a += 5;
    a++;
    --a;
    c = c + 1;
    d = d - 1;
    return a * 10000 + c * 100 + d;
}

int regOuter(int p) {
    int r = regSum(p, p, p, p);   // clobbers the registers used for parameters
    return p * 1000 + r;
}

char regChar(char c) { return c; }
int regPost(int a) { int old = a++; return old * 100 + a; }
int regPre(int a) { return ++a * 100 + a; }
int regWrap(int a) { a++; return a; }
int regCharDec(char c) { c--; return c; }

void testRegParams() {
    check(regSum(1, 2, 3, 4), 4321, "reg params");
    check(regBump(1, 'a', 7), 60000 + 9800 + 6, "reg params update");
    check(regOuter(2), 4222, "callee-saved");
    check(regChar(200), -56, "char param sign-extends");
    check(regPost(5), 506, "post-increment value on reg param");
    check(regPre(5), 606, "pre-increment value on reg param");
    check(regWrap(2147483647), 2147483648, "int param does not wrap at 32 bits");
    check(regCharDec(-128), 127, "char param wraps");
}

void testLocalIncs() {
    int i; char c; long l;
    i = 5; c = 127; l = 10;
    i++; ++i; i--; i += 3;
    check(i, 9, "int local statement inc/dec");
    check(i++, 9, "int local post-inc value");
    check(++i, 11, "int local pre-inc value");
    check(i--, 11, "int local post-dec value");
    c++;
    check(c, -128, "char local wraps on inc");
    check(c--, -128, "char local post-dec value");
    check(c, 127, "char local after dec");
    l--; l--;
    check(l, 8, "long local dec");
    check(--l, 7, "long local pre-dec value");
}

void testCmpBranches() {
    int a, b, r;
    a = -3; b = 2; r = 0;
    if (a < b) { r = r + 1; }
    if (a > b) { r = r + 10; }
    if (a <= -3) { r = r + 100; }
    if (a >= -2) { r = r + 1000; }
    if (a == -3) { r = r + 10000; }
    if (a != -3) { r = r + 100000; }
    check(r, 10101, "compare branches, true and false");
    r = 0;
    if (a > b) { r = 1; } else { r = 2; }
    check(r, 2, "compare branch else");
    if (a < b && b != 2) { r = 3; } else { r = 4; }
    check(r, 4, "compare in && with else");
    while (a < 2) { a++; }
    check(a, 2, "compare in while");
}

void testGlobalIncs() {
    gi = 5; gl = 10; gc = 127;
    gi++; ++gi; gi--;
    check(gi, 6, "int global statement inc/dec");
    check(gi++, 6, "int global post-inc value");
    check(++gi, 8, "int global pre-inc value");
    check(gl--, 10, "long global post-dec value");
    check(gl, 9, "long global after dec");
    gc++;
    check(gc, -128, "char global wraps on inc");
    check(--gc, 127, "char global pre-dec wraps back");
}

void testGlobals() {
    int i;
    gi = 0; gl = 0;
    check(gi, 0, "int global");
    check(gl, 0, "long global");
    check(gc, 'z', "char global kept from before");
    for (i = 0; i < 4; i++) { check(glarr[i] == 0 || i == 1, 1, "global long array"); }
    gi = 5;
    gi += 3;
    gi++;
    ++gi;
    gi -= 1;
    check(gi, 9, "global int arithmetic");
    gi = gi * gi;
    check(gi, 81, "global int product");
    gi = 0;
    check(getGi(), 0, "global seen from a function");
}

void testFiles() {
    char *path = "/tmp/mcc_files_test";
    char buf[16];
    int fd;
    long n;
    fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
    check(fd >= 0, 1, "open with O_CREAT");
    check(write(fd, "hello", 5), 5, "write new file");
    check(close(fd), 0, "close after write");
    fd = open(path, O_RDONLY, 0);
    check(fd >= 0, 1, "reopen read-only");
    n = read(fd, buf, 15);
    buf[n] = 0;
    checkStr(buf, "hello", "contents read back");
    close(fd);
    syscall(SYS_unlink, path, 0, 0);
}

int gotoSameName() {
    goto out;
    return 1;
out:
    return 2;
}

void testGoto() {
    int i, n, done;
    n = 0;
    goto skip;
    n = 1;
skip:
    check(n, 0, "forward goto skips code");
    i = 0;
again:
    i++;
    if (i < 5) { goto again; }
    check(i, 5, "backward goto");
    n = 0;
    for (i = 0; i < 10; i++) {
        for (done = 0; done < 10; done++) {
            if (done == 3) { goto found; }
            n++;
        }
    }
found:
    check(n, 3, "goto out of nested loops");
    done = 0;
    goto done;
    n = 99;
done:
    check(done, 0, "label and local with the same name");
    check(gotoSameName(), 2, "labels are per function");
out:
    check(n, 3, "same label name in two functions");
}

void testMain(int argc, char **argv) {
    check(argc >= 1, 1, "argc");
    check(argv[0][0] != 0, 1, "argv[0]");
}

int main(int argc, char **argv) {
    testLiterals();
    testStrings();
    testArithmetic();
    testOperators();
    testFolding();
    testComparisons();
    testLogic();
    testTernary();
    testAssignment();
    testTypes();
    testPointers();
    testArrays();
    testControl();
    testGoto();
    testScopes();
    testFunctions();
    testGlobals();
    testRegParams();
    testLocalIncs();
    testCmpBranches();
    testGlobalIncs();
    testFiles();
    testMain(argc, argv);
    if (failures) { printf("%d of %d checks FAILED\n", failures, checks); }
    else { printf("all %d checks passed\n", checks); }
    return failures != 0;
}