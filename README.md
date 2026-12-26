# bfci
A simple, small, moderately optimizing compiling interpreter for the [brainfuck](https://esolangs.org/wiki/Brainfuck) programming language, targeting Linux x86-64.

## Compile
```
cc -Wall -Wextra -O3 -s -o bfci bfci.c src/*.c
```

## Test
After compiling `bfci`, run the architecture-neutral behavior suite on a
supported Linux host:
```
sh tests/test.sh ./bfci
```
The suite checks the interpreter, in-memory JIT, and generated executables,
including optimized copies in nested loops. It also checks that a leading loop
test is only removed when no branch targets it.

### AddressSanitizer tape-bounds check
This separate check requires a C compiler with AddressSanitizer support. It
builds an instrumented interpreter and verifies pointer wraparound at the last
tape cell:
```
sh tests/test-tape-bounds.sh
```
If the interpreter accesses beyond its allocated tape, AddressSanitizer reports
the invalid access and the test fails.

## Usage
As a compiler:
```
bfci -o program program.bf
./program
```
```
bfci -o hello -c"+[++[<+++>->+++<]>+++++++]<<<--.<.<--..<<---.<+++.<+.>>.>+.>.>-.<<<<+.[<]>+."
./hello
```
As a compiling interpreter:
```
bfci -x program.bf
```
```
bfci -xc"+[++[<+++>->+++<]>+++++++]<<<--.<.<--..<<---.<+++.<+.>>.>+.>.>-.<<<<+.[<]>+."
```
## Implementation Details
<dl>
  <dt>Cell Behavior</dt>
  <dd>Unsigned 8-bit, wrapping</dd>

  <dt>Tape Behavior</dt>
  <dd>65536 cells, circular</dd>

  <dt>EOF Behavior</dt>
  <dd>Leaves cell unmodified</dd>
</dl>
