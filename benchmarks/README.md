# Performance benchmark

`nested-loops.bf` runs five nested loops of 64 iterations each and updates one
byte 64^5 times (1,073,741,824 updates). It produces only one output byte, so
terminal I/O does not dominate the measurement. The interpreter and generated
executables are checked for the expected output before timing.

Build both runtime images from the repository root, then run the comparison:

```
docker build --platform linux/arm64 --target runtime -t bfci:runtime-arm64 .
docker build --platform linux/amd64 --target runtime -t bfci:runtime-amd64 .
sh benchmarks/run.sh
```

The runner times native AArch64 generated code, Linux AMD64 generated code, and
the AArch64 interpreter. On Apple Silicon, the ARM64 container runs natively
and Docker emulates the AMD64 container. Container startup and compilation are
outside the timed interval. Each mode is run once; repeat the script to compare
results across runs.
