# CHERI FIR Benchmark

This repo experiments on applicability of [CHERI](https://github.com/CHERI-Alliance) RISC-V ISA for DSP by benchmarking the performance of different implementations of FIR filter.

## Getting started

1. Set up [CheriBSD QEMU](https://github.com/CTSRD-CHERI/qemu)
2. Configure correct parameters and paths in [Makefile](./Makefile)
3. Start CheriBSD in QEMU with `make start-qemu`
4. Set up ssh key with `make setup-ssh`
5. Run the tests on target with `make test`
