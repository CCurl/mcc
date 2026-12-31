// runtime.c - the runtime library for programs compiled by mcc (Linux x86-64, no libc).
// A program gets it with #include "runtime.c". mcc.c includes it too.
// When the gcc build includes this file, since __MCC__ is not defined, gcc's libc is used.
// The mcc compiler ignores #ifdef, so all code is included regardless of __MCC__.

// Linux constants under their standard names. Flag and mode values are hex because mcc has no octal
// literals (S_IRUSR is 0x100, which is octal 0400; O_CREAT is 0x40, which is octal 0100; and so on).
// Syscall numbers are decimal, as in the kernel's table.

enum { O_RDONLY = 0, O_WRONLY = 1, O_RDWR = 2, O_CREAT = 0x40, O_TRUNC = 0x200 };
enum { S_IRUSR = 0x100, S_IWUSR = 0x80, S_IRGRP = 0x20, S_IWGRP = 0x10, S_IROTH = 0x4, S_IWOTH = 0x2 };
enum { SEEK_SET = 0, SEEK_END = 2 };
enum {
    SYS_read = 0, SYS_write = 1, SYS_open = 2, SYS_close = 3, SYS_lseek = 8, SYS_brk = 12,
    SYS_exit = 60, SYS_unlink = 87, SYS_clock_gettime = 228
};
enum { CLOCK_REALTIME = 0 };

// #define __MCC__
#ifdef __MCC__

long syscall(long n, long a, long b, long c);

enum { OUT_BUF_MAX = 65536 };
char outBuf[OUT_BUF_MAX];
int outLen;
long heapEnd;

long write(int fd, char *buf, long n) { return syscall(SYS_write, fd, buf, n); }
long read(int fd, char *buf, long n) { return syscall(SYS_read, fd, buf, n); }
int open(char *path, int flags, int mode) { return syscall(SYS_open, path, flags, mode); }
int close(int fd) { return syscall(SYS_close, fd, 0, 0); }
long lseek(int fd, long off, int whence) { return syscall(SYS_lseek, fd, off, whence); }
// ts is a struct timespec: ts[0] is seconds and ts[1] is nanoseconds (both 8 bytes on x86-64)
int clock_gettime(int clk, long *ts) { return syscall(SYS_clock_gettime, clk, ts, 0); }

void flushOut() {
    if (outLen > 0) { write(1, outBuf, outLen); }
    outLen = 0;
}

void exit(int code) {
    flushOut();
    syscall(SYS_exit, code, 0, 0);
}

// bump allocator on top of brk; memory is never freed
void *malloc(long n) {
    long p;
    if (heapEnd == 0) { heapEnd = syscall(SYS_brk, 0, 0, 0); }
    p = heapEnd;
    heapEnd = p + ((n + 15) & ~15);
    syscall(SYS_brk, heapEnd, 0, 0);
    return p;
}

long strlen(char *s) {
    long n = 0;
    while (s[n]) { n++; }
    return n;
}

int strcmp(char *a, char *b) {
    while (*a && *a == *b) { a++; b++; }
    return *a - *b;
}

int strncmp(char *a, char *b, long n) {
    while (n > 0 && *a && *a == *b) { a++; b++; n--; }
    if (n == 0) { return 0; }
    return *a - *b;
}

char *strcpy(char *d, char *s) {
    char *r = d;
    while (*s) { *d++ = *s++; }
    *d = 0;
    return r;
}

// stdout is buffered (flushed by exit); other fds are written byte by byte
void putCh(int fd, int c) {
    char ch = c;
    if (fd != 1) { write(fd, &ch, 1); return; }
    if (outLen >= OUT_BUF_MAX) flushOut();
    outBuf[outLen++] = c;
}

void putStr(int fd, char *s) {
    while (*s) { putCh(fd, *s++); }
}

void putNum(int fd, long v, int base, int isUpper) {
    char tmp[24];
    int n = 0;
    if (v < 0) { putCh(fd, '-'); v = -v; }
    if (v == 0) { putCh(fd, '0'); }
    while (v) {
        char d = (v % base) + '0';
        v = v / base;
        if (d > '9') { d += (isUpper ? 7 : 39); }
        tmp[n++] = d;
    }
    while (n) { putCh(fd, tmp[--n]); }
}

// supports %d, %s, %c, %x, and %X
// %[char] just prints the character( eg- "%a" prints "a")
// NOTE: %l[x] is unnecessary since all numbers are already longs
void vfmt(int fd, char *f, long *args) {
    int n = 0;
    while (*f) {
        if (*f != '%') { putCh(fd, *f++); continue; }
        f++;
        if (*f == 'l') { f++; }
        if (*f == 'd') { putNum(fd, args[n++], 10, 0); }
        else if (*f == 'x') { putNum(fd, args[n++], 16, 0); }
        else if (*f == 'X') { putNum(fd, args[n++], 16, 1); }
        else if (*f == 's') { putStr(fd, (char *)args[n++]); }
        else if (*f == 'c') { putCh(fd, (int)args[n++]); }
        else { putCh(fd, *f); }
        f++;
    }
}

int printf(char *fmt, long a, long b, long c, long d, long e) {
    long args[5];
    args[0] = a; args[1] = b; args[2] = c; args[3] = d; args[4] = e;
    vfmt(1, fmt, args);
    return 0;
}

int dprintf(int fd, char *fmt, long a, long b, long c, long d) {
    long args[4];
    args[0] = a; args[1] = b; args[2] = c; args[3] = d;
    vfmt(fd, fmt, args);
    return 0;
}
#endif // __MCC__

// helper function to get current time in milliseconds
long timer() {
    long ts[2];
    clock_gettime(CLOCK_REALTIME, ts);
    return ts[0] * 1000 + ts[1] / 1000000;
}

// returns 1 if strings are equal, 0 otherwise
int strEq(char *a, char *b) {
    return strcmp(a, b) == 0;
}
