# Team 16 · RISC-V processor

We built a single-cycle RV32I processor in SystemVerilog and developed it into a five-stage pipeline with forwarding, hazard detection and branch recovery. The pipeline incorporates a two-way set-associative write-through data cache and a 16-entry branch target buffer.

We extended the processor with an instruction cache, L2 cache, prefetcher, write buffer, return address stack and gshare branch predictor. The design also supports all eight RV32M operations, a custom histogram instruction (`binc`) and dual-core execution with shared memory.

In the [dual-core test](repo/tb/asm/amo_counter.s), both cores incremented a shared counter 100 times each, producing the expected final count of **200**.
## Processor versions

| Processor | Source | Supplied tests | F1 simulation | Reference PDF |
| --- | --- | --- | --- | --- |
| Single-cycle RV32I | [single-cycle-v1](https://github.com/rchak07/Team16/tree/single-cycle-v1) | 5/5 passed | Passed ([video](repo/tb/evidence/f1-single-cycle.mp4)) | [Video](repo/tb/evidence/pdf-gaussian-single-cycle.mp4) |
| Five-stage pipeline with cache and predictor | [pipelined-cache-predictor](https://github.com/rchak07/Team16/tree/pipelined-cache-predictor) | 5/5 passed | Passed ([video](repo/tb/evidence/f1-pipelined.mp4)) | [Video](repo/tb/evidence/pdf-gaussian-pipelined.mp4) |
| Extended processor | [main at f170dda](https://github.com/rchak07/Team16/tree/f170dda7d27081de1c5cc873ba02a4d8565b6756) | 5/5 passed | Passed ([video](repo/tb/evidence/f1-main.mp4)) | [Video](repo/tb/evidence/pdf-gaussian-main.mp4) |

The single-cycle processor was verified using the [updated F1 testbench](repo/tb/tests/verify.cpp) with its original RTL and assembly. The extended processor was tested with its default single-core configuration and also passed all [37 individual RV32I instruction tests](repo/tb/tests/top-instructions_tb.cpp).

## Running the tests

### Requirements

- Verilator (tested with 5.052)
- GNU Make
- C++17 compiler
- GoogleTest with accessible headers and libraries
- GNU `riscv64-unknown-elf` binutils

Run the following commands from the repository root using a fresh checkout of the extended processor.

**Verilator 4.226.** This version does not recognise `-Wno-SIMILARNAME`. Omit that flag from the three `VFLAGS` commands below. Keep `-CFLAGS -std=c++17` in each command and `-GN_CORES=2` for the dual-core test.

### Processor verification

```bash
cd repo/tb
VFLAGS="-Wno-SIMILARNAME -CFLAGS -std=c++17" bash doit.sh tests/verify.cpp
```

The expected result is **6/6 tests passed**, covering the five supplied programs and the F1 starting lights.

| Test | Expected result in `a0` |
| --- | ---: |
| ADDI and BNE | 254 |
| LI and ADD | 1000 |
| LBU and SB | 300 |
| JAL and RET | 53 |
| Gaussian PDF checksum | 15363 |

### F1 starting lights

To rerun the [F1 program](repo/tb/asm/f1.s) independently after the verification command:

```bash
test_out/obj_dir/Vdut --gtest_filter=CpuTestbench.TestF1
```

The lights illuminate sequentially, clear simultaneously and repeat. The program uses a delay subroutine called through `JAL`.

### Additional verification

Run the following from `repo/tb`.

```bash
# 37 individual RV32I instruction tests
VFLAGS="-Wno-SIMILARNAME -CFLAGS -std=c++17" bash doit.sh tests/top-instructions_tb.cpp

# Dual-core atomic counter test
VFLAGS="-Wno-SIMILARNAME -CFLAGS -std=c++17 -GN_CORES=2" bash doit.sh optional/top-dualcore_tb.cpp

# RV32M arithmetic benchmarks
bash run_m_benchmark.sh

# Custom histogram instruction benchmarks
sh benchmark_binc.sh
```

### Vbuddy demonstrations

Set the serial port in `vbuddy.cfg` and run the following from `repo/tb`.

```bash
./f1_vbuddy.sh
./pdf_vbuddy.sh gaussian
./pdf_vbuddy.sh triangle
./dashboard.sh gaussian
./dashboard.sh gaussian "-GWBUF_EN=1"
```

The [reference PDF program](repo/tb/reference/Reference_Prog.md) groups 8-bit samples into 256 histogram bins and outputs the distribution through register `a0` for display on Vbuddy.

## Team contributions and results

### A · Ahsan Chaudhary — Instruction set and pipeline control

Ahsan extended the instruction decoder and immediate generator to support the RV32I instruction set. For the pipelined processor, he implemented hazard detection, branch misprediction recovery and the preservation of forwarded operands during memory stalls.

Further contributions included `amoadd.w` decoding for atomic memory operations, all eight RV32M arithmetic operations and a custom `binc` instruction to accelerate histogram construction. He also [cross-tested the instruction cache, L2 cache and dashboard counters](repo/tb/integration/d-cross-tests.md).

#### Performance results

| Benchmark | Baseline cycles | Extended cycles | Cycle reduction |
| --- | ---: | ---: | ---: |
| Multiplication | 77 | 9 | 88.31% |
| Division | 301 | 42 | 86.05% |
| Gaussian histogram | 256,300 | 210,211 | 17.98% |
| Triangle histogram | 651,442 | 533,230 | 18.15% |

In the [RV32M benchmarks](repo/tb/run_m_benchmark.sh), multiplying 12,345 by 987 took 77 simulated cycles with the software routine and 9 with `mul` (8.56× speedup). Dividing the product, 12,184,515, by 987 took 301 cycles in software and 42 with `div` (7.17× speedup).

The [histogram benchmarks](repo/tb/benchmark_binc.sh) reduced the inner loop from eight instructions to five using `binc`. All 256 histogram bins matched the reference results for both datasets.

Cycle counts measure complete program execution from reset release until `a0` first reaches the expected result. The histogram measurements were taken with the write buffer disabled. With the write buffer enabled, the [original implementation performed better](docs/plan/phase3/README.md#evidence-we-will-show) because `binc` stores bypass the buffer.

### B · Raunak Chakraborty — Datapath and integration

Raunak built the datapath and integrated the team's work into one processor. He wrote the PC module and instruction memory, then for the pipeline the four stage registers (IF/ID, ID/EX, EX/MEM, MEM/WB) and a register-file write bypass, and wired the five stages together with Ahsan's hazard and redirect units, the data cache and Owais's branch predictor.

For the extended processor he split the top into a core and a top, added the dual-core build (`N_CORES`) with Owais's arbiter, routed `amoadd.w` through Ahsan's read-modify-write sequencer, and put shared flags in an uncached window in the data cache. He also designed the 4-entry write buffer (`WBUF_EN`), which sits between the refill controller and the arbiter and defaults to off, as every new feature does.

He owned `top.sv` and `core.sv` and reviewed every pull request that touched them. He wrote the tests for the ALU and register file, `pc_top`, the branch predictor, the arbiter, the prefetcher, the return address stack and gshare, and kept the [interface document](docs/plan/phase3/interfaces.md) up to date. When a reverted merge left `main` missing the core split, he rebuilt `main` from the split branch and saved the earlier version as the branch `pipelined-cached`.

#### Performance results

| Feature | Benchmark | Baseline cycles | With feature | Cycle reduction |
| --- | --- | ---: | ---: | ---: |
| Write buffer | Gaussian | 256,300 | 181,840 | 29.05% |
| Write buffer | Triangle | 651,442 | 461,283 | 29.19% |
| Write buffer and prefetcher | Gaussian | 256,300 | 176,206 | 31.25% |
| Write buffer and prefetcher | Triangle | 651,442 | 446,660 | 31.44% |

The write buffer acknowledges a store early and drains it in the background, so the CPU no longer waits for memory on every store. Loads and `amoadd.w` wait for it to empty, so only stores speed up, which suits Gaussian, where stores caused most of the remaining slowdown. Run `./demo.sh WBUF_EN` from `repo/tb` to rerun the comparison.

### C · Owais Darwesh — Project planning, memory and branch prediction

Owais planned and coordinated the project, writing the team plan for each phase ([Phase 1](docs/plan/README.md), [Phase 2](docs/plan/phase2/README.md), [Phase 3](docs/plan/phase3/README.md)), which split the processor into four packages and assigned each one to a team member. The plans also fixed the [interfaces](docs/plan/phase3/interfaces.md) between packages, set the gates and deadlines the team worked to, and set up a rotation in which every package was tested by another member. Owais organised the team meetings, tracked progress against each gate and led the choice of extension features for the final phase.

Alongside the planning, Owais built the memory side of the pipeline and the branch prediction: the slow main memory (`main_mem`, with a `LATENCY` parameter), the refill controller between the data cache and memory, the `pc_top` rework for pipelined fetch and a 16-entry branch target buffer with 2-bit counters. For the extended processor Owais added the round-robin arbiter that lets both cores share memory, a next-line prefetcher, a 4-entry return address stack and a gshare option, each behind a parameter that defaults to off (`PREFETCH_EN`, `RAS_EN`, `GSHARE_EN`). For the Lab 4 CPU Owais wrote the control unit (`addi`, `bne`) and the sign extension block and unit-tested the ALU and register file. In Phase 1 Owais wrote the data memory and integrated packages A, B and C into the single-cycle `top.sv`, and later tested Ahsan's hazard unit and RV32M operations through the pipeline ([hazard programs](repo/tb/tests/top-hazards_tb.cpp), [edge cases](repo/tb/asm/m_edge.s)).

#### Performance results

| Feature | Benchmark | Baseline cycles | With feature | Cycle reduction |
| --- | --- | ---: | ---: | ---: |
| Branch predictor | `1_addi_bne` | 1,278 | 772 | 39.59% |
| Branch predictor | Gaussian | 288,041 | 256,309 | 11.02% |
| Branch predictor | Triangle | 731,265 | 651,451 | 10.91% |
| Prefetcher | Gaussian | 256,309 | 252,579 | 1.46% |
| Prefetcher | Triangle | 651,451 | 641,732 | 1.49% |

All rows use memory latency 6 and were [measured in the order the features were merged](docs/plan/phase3/README.md#evidence-we-will-show). The predictor removes most of the two-cycle taken-branch penalty, bringing `1_addi_bne` close to the single-cycle processor's 766 cycles. The return address stack cut mispredictions on both PDF programs from 14 to 12, because subroutine returns are now predicted instead of always mispredicting.

### D · Ilyas Ourida — Caches, verification and Vbuddy

Ilyas designed and wrote the two-way set-associative, write-through data cache with LRU replacement, and added an instruction cache and an L2 cache. Each new cache sits behind a parameter that defaults to off (`ICACHE_EN`, `L2_EN`), and all CPU tests pass with each one off and on. In Phase 1 he wrote the ALU, register file and branch unit, and he tested parts of packages A and B.

He wrote the [benchmark](repo/tb/tests/top-benchmark_tb.cpp) used for most of the team's cycle measurements, and three Vbuddy testbenches: the F1 lights, the PDF plot and a live dashboard showing CPI, data cache hit rate and mispredictions. The Vbuddy videos for all three processor versions are in [repo/tb/evidence](repo/tb/evidence/).

#### Performance results

| Feature | Benchmark | Baseline cycles | With feature | Cycle reduction |
| --- | --- | ---: | ---: | ---: |
| Data cache | Gaussian, memory latency 6 | 498,041 | 288,041 | 42.17% |
| L2 cache | Conflict program, memory latency 6 | 248 | 164 | 33.87% |
| L2 cache | Conflict program, memory latency 12 | 392 | 182 | 53.57% |

The data cache was measured on the pipelined processor before the branch predictor was added, with a 96.8% hit rate on Gaussian. The L2 rows use Ahsan's [conflict program](repo/tb/integration/d-cross-tests.md), which reads three addresses that clash in the L1 but fit in the L2. On the PDF programs every miss is the first use of a line, so the L2 saves only about 270 cycles at latency 12. With a 6-cycle instruction memory, the instruction cache keeps Gaussian within 36 cycles of a perfect instruction memory (256,336 against 256,300).

To compare any feature off and on, run `./demo.sh ICACHE_EN` from `repo/tb`. It also accepts `L2_EN`, `PREFETCH_EN`, `WBUF_EN`, `RAS_EN` and `GSHARE_EN`.

## Submission documents

- [Personal statements](personal-statements/)
- [Team AI declaration](ai-declaration/README.md)
- [RTL file authors](repo/rtl/README.md)
