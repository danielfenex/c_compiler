# c_compiler

A C compiler for basic arithmetic expressions and simple `main` functions on x86-64 Linux.

## Supported features

- Decimal integer literals and 64-bit arithmetic with binary `+`, `-`, `*`, and signed `/`.
- Parentheses, operator precedence, and left associativity.
- Standalone expressions with a printed syntax tree.
- `int main()` or `int main(void)` with zero or more `write` calls and an optional final `return` expression. Falling off the end returns zero.
- Direct Linux `write` syscalls with a literal file descriptor, string, and byte count. Strings support `\n`, `\t`, `\r`, `\0`, `\\`, and `\"`.
- Diagnostics for invalid characters, malformed syntax, oversized integers, and write counts that exceed the string's storage.

The compiler tokenizes the input, builds a syntax tree with a recursive descent parser, and emits assembly in `out.s`. GNU `as` produces `out.o`, and GNU `ld` links it into `a.out`.

## Build and run

Use GNU Make, a C99 compiler, and GNU Binutils on x86-64 Linux. Pass the source as one quoted argument.

```sh
make
./cc 'int main(void) { write(1, "hello world!\n", 13); }' && ./a.out
```

This prints `hello world!` followed by a newline. File descriptor 1 is standard output.

```sh
./cc '1 + 2 * 3' && ./a.out
echo $?  # 7
```

The executable returns the low eight bits of the result as its exit status. Each compilation reuses the same output filenames. Run `make clean` to remove build outputs.

This is a small C subset. Variables, general function calls, control flow, and preprocessing are unsupported.
