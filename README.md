# bfci
A simple, small, moderately optimizing compiling interpreter for the [brainfuck](https://esolangs.org/wiki/Brainfuck) programming language, targeting Linux x86-64.

## Build and test

The compiler emits Linux x86-64 executables. Build and run its tests in a Linux
AMD64 container (on Apple Silicon, Docker Desktop runs this platform using
emulation):

```
docker build --platform linux/amd64 --target test -t bfci:test .
```

The multi-stage Dockerfile also provides a small runtime image:

```
docker build --platform linux/amd64 --target runtime -t bfci:amd64 .
```

For development inside a Linux AMD64 environment, `make` builds the compiler
and `make test` checks interpreter, in-memory execution, and generated
executables against the same behavior cases.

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
