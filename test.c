// test.c - unit tests for mcc. They only use the mcc subset, so the same file is compiled by mcc
// itself (make test) and, as a check on the expected values, by gcc: gcc -w -o t test.c
int printf(char *fmt, ...);
int strcmp(char *a, char *b);

#define DEF_SZ 12345
#define DEF_NEG -7
#define DEF_BIG 5000000000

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

int gi;
char gc;
long gl;
int garr[8];
char gbuf[16];
long glarr[4];
int genumArr[C];
int gca, gcb[3], gcc;
int *gp;
int gInit = 7, gNeg = -9;
char gcInit = -3;
long glInit = -5;
char dbuf[DEF_SZ];
int counter;

int add(int a, int b) { return a + b; }
int inc() { counter++; return 1; }
int noArgs() { return 42; }
int len(char *s) { int n = 0; while (s[n]) n++; return n; }
int getGi() { return gi; }
void setGi(int v) { gi = v; }
void swap(int *a, int *b) { int t = *a; *a = *b; *b = t; }
int *at(int *a, int i) { return a + i; }
long mul(long a, long b) { return a * b; }
char nextChar(char c) { return c + 1; }
char *pick(char *a, char *b, int first) { return first ? a : b; }
int sum6(int a, int b, int c, int d, int e, int f) { return a + 10 * b + 100 * c + 1000 * d + 10000 * e + 100000 * f; }
int mix(char c, long l, int *p, char *s, int i, long m) { return c + l + *p + s[0] + i + m; }
int fact(int n) { if (n <= 1) return 1; return n * fact(n - 1); }
int fib(int n) { if (n < 2) return n; return fib(n - 1) + fib(n - 2); }
int depth(int n) { if (n == 0) return 0; return 1 + depth(n - 1); }
int isEven(int n);
int isOdd(int n) { if (n == 0) return 0; return isEven(n - 1); }
int isEven(int n) { if (n == 0) return 1; return isOdd(n - 1); }

// the six relations, once as values and once as conditions; both must give the same mask
int relValue(int a, int b) { return (a < b) + 2 * (a > b) + 4 * (a <= b) + 8 * (a >= b) + 16 * (a == b) + 32 * (a != b); }
int relIf(int a, int b) {
    int r = 0;
    if (a < b) r += 1;
    if (a > b) r += 2;
    if (a <= b) r += 4;
    if (a >= b) r += 8;
    if (a == b) r += 16;
    if (a != b) r += 32;
    return r;
}

// ---------------------------------------------------------------- tests

void testLiterals() {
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
    for (i = 0; i < 5; i++) buf[i] = "hello"[i];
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

int fusedBranch(int a, int b) {
    int r = 0;
    if (a < b) r = r + 1;
    if (a >= b) r = r + 2;
    if (!(a == b)) r = r + 4;
    return r;
}

int bigBranch(long a) {
    if (a == 5000000000) return 2;
    if (a < 5000000000) return 1;
    return 0;
}

void testConstMulShift() {
    long x = -7;
    long y = 13;
    int n = 3;
    check(y * 8, 104, "multiply by 8");
    check(y * 1, 13, "multiply by 1");
    check(y * 0, 0, "multiply by 0");
    check(y * 6, 78, "multiply by 6");
    check(y * -3, -39, "multiply by -3");
    check((y * 2147483647) / 2147483647, 13, "multiply by the largest immediate");
    check(y << 3, 104, "shift left by a constant");
    check(x >> 2, -2, "arithmetic shift right by a constant");
    check(y << n, 104, "shift left by a variable");
    check(x >> n, -1, "arithmetic shift right by a variable");
}

void testComparisons() {
    check(fusedBranch(1, 2), 5, "fused branch 1 < 2");
    check(fusedBranch(2, 2), 2, "fused branch 2 == 2");
    check(fusedBranch(3, 2), 6, "fused branch 3 > 2");
    check(bigBranch(4999999999), 1, "branch on a constant too big for an immediate");
    check(bigBranch(5000000000), 2, "branch on a constant too big for an immediate, equal");
    {
        int a = 1;
        int b = 2;
        int t = a < b;
        check(t + (a < b), 2, "comparison used as a value and in a branch");
        if (t) check(t, 1, "branch on a comparison stored in a variable");
    }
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
    if (0 && inc()) counter += 100;
    check(counter, 0, "&& skips right when left is false");
    if (1 || inc()) counter += 0;
    check(counter, 0, "|| skips right when left is true");
    if (1 && inc()) counter += 0;
    check(counter, 1, "&& evaluates right when left is true");
    if (0 || inc()) counter += 0;
    check(counter, 2, "|| evaluates right when left is false");
    if (a < c && inc() && c > 100) counter += 100;
    check(counter, 3, "three-way and");
    if (a > 0 && c > 0 && b == 0) counter = 50;
    check(counter, 50, "three-way and in a condition");
    if (a == 3 || b == 3 || c == 3) counter = 60;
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
    long l = 1, m;
    int k;
    int rx = 10, ry, rz;
    char rc = 250;
    long rl = 5;
    i = 7;
    check(i, 7, "assign");
    rx++;
    rx += 4;
    rx -= 2;
    check(rx, 13, "rmw int local");
    rc += 10;
    check(rc, 4, "rmw char local wraps");
    rl -= 7;
    check(rl, -2, "rmw long local");
    ry = rx++;
    check(ry * 100 + rx, 1314, "rmw postfix value kept");
    rz = (rx += 1);
    check(rz * 100 + rx, 1515, "rmw compound value kept");
    check(gInit + gNeg, -2, "global int initialiser");
    check(gcInit, -3, "global char initialiser");
    check(glInit * 2, -10, "global long initialiser");
    check(DEF_SZ + DEF_NEG, 12338, "#define int constant");
    check(DEF_BIG / 1000000, 5000, "#define 64-bit constant");
    dbuf[DEF_SZ - 1] = 9;
    check(dbuf[DEF_SZ - 1], 9, "#define array size");
    gInit++;
    check(gInit, 8, "rmw on initialised global");
    gi = 5;
    gi++;
    gi += 3;
    check(gi, 9, "rmw int global");
    gc = 250;
    gc += 10;
    check(gc, 4, "rmw char global wraps");
    gl = 5;
    gl -= 7;
    check(gl, -2, "rmw long global");
    gi = 3;
    ry = gi++;
    check(ry * 100 + gi, 304, "rmw global postfix value kept");
    gi = 0;
    i += 3;
    check(i, 10, "+=");
    i -= 4;
    check(i, 6, "-=");
    i *= 5;
    check(i, 30, "*=");
    i /= 4;
    check(i, 7, "/=");
    i %= 4;
    check(i, 3, "%=");
    i <<= 3;
    check(i, 24, "<<=");
    i >>= 2;
    check(i, 6, ">>=");
    i &= 3;
    check(i, 2, "&=");
    i |= 5;
    check(i, 7, "|=");
    i ^= 2;
    check(i, 5, "^=");
    m = 2;
    m <<= 40;
    check(m >> 40, 2, "<<= on long");
    i = 3;
    i = i *= 2;
    check(i, 6, "compound assignment as an expression");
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
    c = 200;
    check(c, -56, "char holds 8 bits, signed");
    k = c;
    check(k, -56, "char widens with its sign");
    for (k = 0; k < 40; k++) l += l;
    check(l >> 30, 1024, "long holds 64 bits");
    check(l / 1000000, 1099511, "long division");
    check(2199023255552, 2199023255552, "decimal literal wider than int");
    check(0x100000001, 4294967297, "hex literal wider than int");
    l += 5;
    l -= 3;
    check(l - (l >> 1 << 1), 0, "long += and -=");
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
    for (i = 0; i < 5; i++) a[i] = i * 10;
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
    int enumArr[D];
    int ca, cb[3], cc;
    char c[8];
    long l[4];
    int i, j;
    enumArr[D - 1] = 7;
    check(enumArr[10], 7, "local array sized by enum constant");
    cb[2] = 4; ca = 1; cc = 2;
    check(ca + cb[2] + cc, 7, "comma list mixing scalars and an array");
    for (i = 0; i < 8; i++) { a[i] = i * 3; c[i] = i + 60; }
    for (i = 0; i < 4; i++) l[i] = i * 100000;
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
    for (i = 0; i < 8; i++) garr[i] = i;
    j = 0;
    for (i = 0; i < 8; i++) j += garr[i];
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
    if (1) n = 1;
    check(n, 1, "if");
    if (0) n = 2; else n = 3;
    check(n, 3, "else");
    if (0) n = 4; else if (1) n = 5; else n = 6;
    check(n, 5, "else if");
    n = 0;
    if (1) if (0) n = 1; else n = 2;
    check(n, 2, "else binds to the nearest if");
    i = 0;
    while (i < 10) i++;
    check(i, 10, "while");
    i = 0; n = 0;
    while (1) {
        i++;
        if (i < 5) continue;
        if (i > 8) break;
        n += i;
    }
    check(n, 5 + 6 + 7 + 8, "while with continue and break");
    i = 0; n = 0;
    do { i++; n += i; } while (i < 0);
    check(n, 1, "do runs its body once");
    i = 0; n = 0;
    do { i++; if (i < 3) continue; n += i; } while (i < 6);
    check(n, 3 + 4 + 5 + 6, "do with continue goes to the condition");
    i = 0;
    do { i++; if (i == 4) break; } while (1);
    check(i, 4, "do with break");
    n = 0;
    for (i = 0; i < 10; i++) n += i;
    check(n, 45, "for");
    n = 0;
    for (int k = 0; k < 5; k++) n += k;
    check(n, 10, "for with a declaration");
    n = 0;
    for (int k = 1; k <= 3; k++) n += k * 100;
    check(n, 600, "a second for reusing the name");
    n = 0;
    for (i = 0; i < 20; i++) {
        if (i == 3 || i == 5) continue;
        if (i >= 8) break;
        n += i;
    }
    check(n, 0 + 1 + 2 + 4 + 6 + 7, "for with continue and break");
    check(i, 8, "loop variable after break");
    n = 0;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++) {
            if (j > i) break;
            n++;
        }
    check(n, 10, "break leaves only the inner loop");
    for (i = 0; i < 10; i++) a[i] = i * i;
    found = -1;
    for (i = 0; i < 10 && found < 0; i++)
        if (a[i] > 20) found = i;
    check(found, 5, "search with a compound condition");
    i = 0;
    while (i < 10 && a[i] != 49) i++;
    check(i, 7, "while with a compound condition");
    n = 0;
    for (i = 10; i > 0; i -= 3) n++;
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
    for (int x = 10; x < 12; x++) check(x >= 10, 1, "for variable hides the outer one");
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

void testGlobals() {
    gca = 1; gcb[2] = 4; gcc = 2;
    check(gca + gcb[2] + gcc, 7, "global comma list mixing scalars and an array");
    genumArr[C - 1] = 9;
    check(genumArr[9], 9, "global array sized by enum constant");
    int i;
    gi = 0; gl = 0;
    check(gi, 0, "int global");
    check(gl, 0, "long global");
    check(gc, 'z', "char global kept from before");
    for (i = 0; i < 4; i++) check(glarr[i] == 0 || i == 1, 1, "global long array");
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

void testMain(int argc, char **argv) {
    check(argc >= 1, 1, "argc");
    check(argv[0][0] != 0, 1, "argv[0]");
}

void testRegister() {
    register int i, s, a, b;
    register char c;
    int x, *p;
    register int k;
    s = 0;
    i = 5;
    while (i--) s++;
    check(s, 5, "register counting loop");
    check(i, -1, "register decrement past zero");
    c = -1;
    check(c, -1, "register char sign-extends");
    s = 0;
    for (register int j = 0; j < 3; j++) s += j;
    check(s, 3, "register in for-init");
    x = 3;
    p = &x;
    *p = 7;
    check(x, 7, "register local whose address is taken stays in memory");
    k = 2;
    check(k, 2, "register local after address-taken local");
    a = 5;
    b = a;
    a = a - 1;
    check(b, 5, "copy keeps the value from before its source changed");
    check(a, 4, "register local updated after a copy");
}

void testLong() {
    long l, big;
    int i;
    long *lp;
    check(sizeof(long), 8, "sizeof long");
    big = 65536;
    big = big * 65536;                          // 2^32, beyond the int range
    check(big, mul(65536, 65536), "long multiply past 32 bits");
    l = 1;
    l = l << 40;
    check(l > big, 1, "long shift past 32 bits");
    i = 5;
    l = big + i;
    check(l - big, 5, "int added to long keeps the long value");
    check(l > i, 1, "long compared with int");
    l = 0;
    l = l - 1;
    check(l, -1, "long negative");
    lp = &glarr[3];
    check(lp - glarr, 3, "pointer difference of long pointers");
    check((lp - glarr) * 1073741824 / 1073741824, 3, "pointer difference has type long");
    check(mul(big, 2) / big, 2, "long argument and return value");
}

int inMax(int a, int b) {
    if (a > b) return a;
    return b;
}

int inBump(int *p) { *p = *p + 1; return *p; }

int inFact(int n) {
    if (n < 2) return 1;
    return n * inFact(n - 1);
}

int inReg(int a) {
    register int t;
    t = a * 2;
    return t + 1;
}

void testInline() {
    int v, r;
    check(inMax(2, 5) + inMax(7, 1) * 10, 75, "inlined function with two returns, called twice");
    v = 3;
    r = inBump(&v);
    check(r + v, 8, "inlined pointer parameter");
    check(inFact(4), 24, "recursive function is called, not inlined");
    check(inReg(3) + inReg(4), 16, "inlined register local");
}

int main(int argc, char **argv) {
    testLiterals();
    testStrings();
    testArithmetic();
    testOperators();
    testFolding();
    testComparisons();
    testConstMulShift();
    testLogic();
    testTernary();
    testAssignment();
    testTypes();
    testPointers();
    testArrays();
    testControl();
    testScopes();
    testFunctions();
    testGlobals();
    testRegister();
    testInline();
    testLong();
    testMain(argc, argv);
    if (failures) printf("%d of %d checks FAILED\n", failures, checks);
    else printf("all %d checks passed\n", checks);
    return failures != 0;
}
