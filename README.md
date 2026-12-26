# bfci
A simple, small, moderately optimizing compiling interpreter for the [brainfuck](https://esolangs.org/wiki/Brainfuck) programming language, targeting Linux x86-64 and AArch64.

## Build and test

The compiler emits executables for the architecture on which it is running by
default. Select another Linux output architecture with `--target-arch` (only
available with `-o`):

```
bfci -o program --target-arch aarch64 program.bf
```

`-x` always executes native machine code in the running process. Test both
backends in Linux containers:

```
docker build --platform linux/amd64 --target test -t bfci:test-amd64 .
docker build --platform linux/arm64 --target test -t bfci:test-arm64 .
```

On Apple Silicon, the ARM64 container runs natively and the AMD64 container
uses emulation. The multi-stage Dockerfile also provides a small runtime image:

```
docker build --platform linux/amd64 --target runtime -t bfci:runtime-amd64 .
docker build --platform linux/arm64 --target runtime -t bfci:runtime-arm64 .
```

In a supported Linux environment, `make` builds the compiler and `make test`
checks interpreter, in-memory execution, generated executables, and target
architecture selection.

## Performance benchmark

See [benchmarks/README.md](benchmarks/README.md) for the CPU-bound benchmark
and commands to compare native ARM64 code, emulated AMD64 code, and the ARM64
interpreter.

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
