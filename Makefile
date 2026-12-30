all: mcc

# stage0: mcc built by gcc; stage1: mcc compiled by stage0 and assembled by fasm (a libc-free
# executable); stage2: mcc compiled by stage1.
mcc0: mcc.c mcc.h runtime.c asm-gen.c
	gcc -w -o $@ mcc.c

mcc1.asm: mcc0
	./mcc0 mcc.c > $@

mcc1: mcc1.asm
	fasm mcc1.asm $@ && chmod +x $@

mcc: mcc1
	cp mcc1 mcc

# the compiler must reproduce itself exactly
check: mcc1
	./mcc1 mcc.c > mcc2.asm && cmp mcc1.asm mcc2.asm && echo "self-hosting OK"

# unit tests (test.c, compiled by mcc), dead-function removal, and error reporting
test: mcc
	./mcc test.c > test.asm && fasm test.asm test_mcc && chmod +x test_mcc && ./test_mcc
	@printf '#include "runtime.c"\nint main() { return 3; }\n' > t_small.c; ./mcc t_small.c > t_small.asm && fasm t_small.asm t_small > /dev/null; \
	if [ `wc -c < t_small` -lt 1000 ]; then echo "unused runtime functions are dropped"; else echo "FAIL: tiny program is too big"; exit 1; fi
	@fail=0; \
	expect() { printf '%s\n' "$$1" > t_err.c; ./mcc t_err.c > /dev/null 2> t_err.txt; \
	  if [ $$? -ne 1 ] || ! grep -q "$$2" t_err.txt; then echo "FAIL: expected '$$2' for: $$1"; fail=1; fi; }; \
	expect 'int main() { return foo(); }' 'undeclared function'; \
	expect 'int main() { return x; }' 'undefined identifier'; \
	expect 'int main() { return 1 }' 'expected token'; \
	expect 'int main() { break; }' 'outside a loop'; \
	expect 'int main() { goto nowhere; }' 'undefined label nowhere'; \
	expect 'int main() { a: ; a: ; }' 'duplicate label a'; \
	expect 'int main() { goto 1; }' 'goto needs a label name'; \
	expect 'int x; int main() { return x(); }' 'not a function'; \
	expect 'int main() { 1 = 2; }' 'lvalue required'; \
	expect 'int main() { return *1; }' 'dereference of non-pointer'; \
	expect 'int f(int a) { return a; } int main() { return f(1,2,3,4,5,6,7); }' 'too many arguments'; \
	expect 'int main() { char *s = "abc; }' 'bad string literal'; \
	./mcc nofile.c > /dev/null 2> t_err.txt; if [ $$? -ne 1 ] || ! grep -q 'cannot open' t_err.txt; then echo "FAIL: missing input file"; fail=1; fi; \
	./mcc > /dev/null 2> t_err.txt; if [ $$? -ne 1 ] || ! grep -q usage t_err.txt; then echo "FAIL: usage message"; fail=1; fi; \
	rm -f t_err.c t_err.txt t_small.c t_small.asm t_small; \
	if [ $$fail -eq 0 ]; then echo "error reporting OK"; fi; exit $$fail

clean:
	rm -f mcc mcc0 mcc1 mcc1.asm mcc2.asm test.asm test_mcc t_err t_err.c t_err.txt t_small t_small.c t_small.asm bench

bench: bench.c mcc
	./mcc bench.c > bench.asm && fasm bench.asm bench && chmod +x bench

build: ./mcc $(SRC).c
	./mcc $(SRC).c > $(SRC).asm && fasm $(SRC).asm $(SRC) && chmod +x $(SRC)

bin: mcc
	cp -u -p mcc ~/bin/

.PHONY: all check test clean build bin
