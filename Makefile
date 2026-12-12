all: mcc

# stage0: mcc built by gcc; stage1: mcc compiled by stage0 (a libc-free executable);
# stage2: mcc compiled by stage1. mcc looks for mcc.c (its runtime) next to its own executable.
mcc0: mcc.c mcc.h
	gcc -w -o $@ mcc.c

mcc1: mcc0
	./mcc0 -o $@ mcc.c

mcc: mcc1
	cp mcc1 mcc

# the compiler must reproduce itself exactly
check: mcc1
	./mcc1 -o mcc2 mcc.c && cmp mcc1 mcc2 && echo "self-hosting OK"

# unit tests (test.c, compiled by mcc), listing/binary consistency, and error reporting
test: mcc check
	./mcc -o test_mcc test.c && ./test_mcc
	./mcc -S -o test_mcc_s test.c > test.lst && cmp test_mcc test_mcc_s && echo "-S leaves the executable unchanged"
	@fail=0; \
	expect() { printf '%s\n' "$$1" > t_err.c; ./mcc -o t_err t_err.c 2> t_err.txt; \
	  if [ $$? -ne 1 ] || ! grep -q "$$2" t_err.txt; then echo "FAIL: expected '$$2' for: $$1"; fail=1; fi; }; \
	expect 'int main() { return foo(); }' 'undeclared function'; \
	expect 'int main() { return x; }' 'undefined identifier'; \
	expect 'int main() { return 1 }' 'expected token'; \
	expect 'int f(); int main() { return f(); }' 'never defined'; \
	expect 'int main() { break; }' 'outside a loop'; \
	expect 'int x; int main() { return x(); }' 'not a function'; \
	expect 'int main() { 1 = 2; }' 'lvalue required'; \
	expect 'int main() { return *1; }' 'dereference of non-pointer'; \
	expect 'int f(int a) { return a; } int main() { return f(1,2,3,4,5,6,7); }' 'too many arguments'; \
	expect 'int f() { return 0; }' 'main or exit'; \
	expect 'int main() { char *s = "abc; }' 'bad string literal'; \
	./mcc nofile.c 2> t_err.txt; if [ $$? -ne 1 ] || ! grep -q 'cannot open' t_err.txt; then echo "FAIL: missing input file"; fail=1; fi; \
	./mcc 2> t_err.txt; if [ $$? -ne 1 ] || ! grep -q usage t_err.txt; then echo "FAIL: usage message"; fail=1; fi; \
	rm -f t_err.c t_err.txt t_err; \
	if [ $$fail -eq 0 ]; then echo "error reporting OK"; fi; exit $$fail

clean:
	rm -f mcc mcc0 mcc1 mcc2 test_mcc test_mcc_s test.lst t_err t_err.c t_err.txt a.out

.PHONY: all check test clean
