all: mcc

# stage0: mcc built by gcc; stage1: mcc compiled by stage0 and assembled by fasm (a libc-free
# executable); stage2: mcc compiled by stage1. mcc looks for mcc.c (its runtime) next to itself.
mcc0: mcc.c mcc.h
	gcc -Wall -Wextra -fno-builtin -o $@ mcc.c

mcc1.asm: mcc0
	./mcc0 mcc.c > $@

mcc1: mcc1.asm
	fasm -m 65536 mcc1.asm $@ && chmod +x $@

mcc: mcc1
	cp mcc1 mcc

# the compiler must reproduce itself exactly
check: mcc1
	./mcc1 mcc.c > mcc2.asm && cmp mcc1.asm mcc2.asm && echo "self-hosting OK"

# unit tests (test.c, compiled by mcc), dead-function removal, and error reporting
test: mcc check
	./mcc test.c > test.asm && fasm test.asm test_mcc && chmod +x test_mcc && ./test_mcc
	@printf 'int main() { return 3; }\n' > t_small.c; ./mcc t_small.c > t_small.asm && fasm t_small.asm t_small > /dev/null; \
	if [ `wc -c < t_small` -lt 1000 ]; then echo "unused runtime functions are dropped"; else echo "FAIL: tiny program is too big"; exit 1; fi
	@printf 'void f1() { register int i; i = 5; while (i--); }\nvoid main() { f1(); }\n' > t_reg.c; \
	if ./mcc t_reg.c | grep -q 'rbx'; then echo "register locals in earlier functions are promoted"; else echo "FAIL: register local in an earlier function is not promoted"; rm -f t_reg.c t_small.c t_small.asm t_small; exit 1; fi; rm -f t_reg.c
	@fail=0; \
	expect() { printf '%s\n' "$$1" > t_err.c; ./mcc t_err.c > /dev/null 2> t_err.txt; \
	  if [ $$? -ne 1 ] || ! grep -q "$$2" t_err.txt; then echo "FAIL: expected '$$2' for: $$1"; fail=1; fi; }; \
	expect 'int main() { return foo(); }' 'undeclared function'; \
	expect 'int main() { return x; }' 'undefined identifier'; \
	expect 'int main() { return 1 }' 'expected token'; \
	expect 'int main() { break; }' 'outside a loop'; \
	expect 'int x; int main() { return x(); }' 'not a function'; \
	expect 'int main() { 1 = 2; }' 'lvalue required'; \
	expect 'int main() { return *1; }' 'dereference of non-pointer'; \
	expect 'int f(int a) { return a; } int main() { return f(1,2,3,4,5,6,7); }' 'too many arguments'; \
	expect 'int main() { char *s = "abc; }' 'bad string literal'; \
	./mcc nofile.c > /dev/null 2> t_err.txt; if [ $$? -ne 1 ] || ! grep -q 'cannot open' t_err.txt; then echo "FAIL: missing input file"; fail=1; fi; \
	./mcc > /dev/null 2> t_err.txt; if [ $$? -ne 1 ] || ! grep -q usage t_err.txt; then echo "FAIL: usage message"; fail=1; fi; \
	rm -f t_err.c t_err.txt t_small.c t_small.asm t_small; \
	if [ $$fail -eq 0 ]; then echo "error reporting OK"; fi; exit $$fail

# compile one program: make build FILE=prog.c  writes prog.asm and the executable prog
build: mcc
	@test -n "$(FILE)" || { echo "usage: make build FILE=prog.c"; exit 1; }
	./mcc $(FILE) > $(FILE:.c=.asm) && fasm $(FILE:.c=.asm) $(FILE:.c=) > /dev/null && chmod +x $(FILE:.c=)

clean:
	rm -f mcc mcc0 mcc1 mcc1.asm mcc2.asm test.asm test_mcc t_err t_err.c t_err.txt t_small t_small.c t_small.asm

.PHONY: all check test build clean
