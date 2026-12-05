# Team16 Phase 3 plan: dual-core, M extension, custom instruction, deeper memory, better prediction

**Wed 2 Dec → Mon 7 Dec** · checkpoint **Thu 3** · go / no-go **Sat 5** · feature freeze **Mon 7, night** · submission **Fri 11 Dec, 23:59**

Phase 2 plan: [../phase2/README.md](../phase2/README.md) · Contract between packages: [interfaces.md](interfaces.md)

![Phase 3 top level by package](system.svg)

---

## The goal

By **Mon 7 Dec at night**, the verified pipeline with its cache and predictor (today's `main`) also has:

- **two cores** sharing one memory system,
- the **M extension** (multiply and divide) and a **custom instruction** (`binc`),
- a **deeper memory system**: instruction cache, write buffer, prefetcher and L2,
- **better prediction**: a return address stack and gshare,
- **Vbuddy evidence** (F1 and PDF) and a **dashboard** that shows what each feature buys.

Every feature sits behind a switch, so one build can show it **off vs on**. With every switch off, the CPU is exactly today's `main`.

| Checkpoint | When | Done means |
|---|---|---|
| **Checkpoint** | **Thu 3** | `core`/`top` split merged, amoadd decode merged, switch and signal names and the `Lock` signal agreed in [interfaces.md](interfaces.md). Vbuddy runs F1 and PDF. |
| **Go / no-go** | **Sat 5, night** | Dual-core: keep going or stop and write it up. Custom instruction: `binc`, or the `lbux` fallback. |
| **Freeze** | **Mon 7, night** | Every feature merged to `main`, all tests pass, benchmark rows filled in. No new RTL after this. |

Tue 8 to Fri 11 is evidence week: videos, the README results table, personal statements and the AI Usage Declaration.

## Where we start (Wed 2 Dec, `main` at `56e05ab`)

| Already on `main` | What it means for Phase 3 |
|---|---|
| `main_mem` with `LATENCY` (default 6), and its handshake rules **M1–M3** in [phase2/interfaces.md section 5](../phase2/interfaces.md#5-cache--pipeline-d-and-c-used-by-a-and-b) | Slow memory and the memory interface are done. Every new memory block (L2, arbiter, write buffer, prefetcher) uses these ports and rules |
| `top-benchmark_tb.cpp` counts cycles, loads, misses and stores by reading internal wires | No counters are needed in the RTL. The dashboard is the Vbuddy view of this harness |
| BTB predictor (16 entries, 2-bit counters) wired into fetch. PR #46 adds its benchmark row | Done. The RAS and gshare go inside `branch_predictor.sv` |
| `refill_controller.sv` | Exists but is **not instantiated**: the cache talks straight to `main_mem`. The prefetcher lives here (C) |
| Write-through cache: each store stalls about 6 cycles | About 94k cycles of gaussian `5_pdf` (Phase 2 notes). The write buffer goes after this |
| Tag `single-cycle-v1` | Single-cycle version is safe. The pipelined version still needs a tag (ground rules) |
| `redirect_unit` already checks the predicted **target**, not only taken / not taken | A `ret` predicted by the RAS is checked for free; a wrong target redirects as today |

Not on any branch yet: Vbuddy testbench, M extension, RAS, gshare, prefetcher, instruction cache, L2, arbiter, dual-core, atomics, custom instruction, write buffer.

## Target design

![Inside core.sv](core.svg)

| Feature | Where | Owner | Switch | Shown by |
|---|---|---|---|---|
| `core` / `top` split | `core.sv`, `top.sv` | **B** | none (pure move) | all tests and benchmark numbers unchanged |
| Dual-core + `amoadd.w` | `top.sv`, MEM | **B** (decode **A**) | `N_CORES` | two-core pdf: same plot, about half the build cycles |
| M extension | ID, EX | **A** | `M_EN` | own test program: `mul`/`div` vs a shift-and-add loop |
| `binc` custom instruction | ID, MEM | **A** | `BINC_EN` | pdf loop 8 → 5 instructions per byte, same `a0` |
| Write buffer | below the L1 | **B** | `WBUF_EN` | gaussian cycles drop (stores stop stalling) |
| Arbiter | `top.sv` | **C** | with `N_CORES` | two cores share one memory |
| Prefetcher | `refill_controller.sv` | **C** | `PREFETCH_EN` | miss rate on `5_pdf` |
| RAS | `branch_predictor.sv` | **C** | `RAS_EN` | mispredicts on F1 and `4_jal_ret` |
| gshare | `branch_predictor.sv` | **C** | `GSHARE_EN` | mispredict rate against the BTB alone |
| Vbuddy testbench | `tb/` | **D** | none | F1 video, PDF plots |
| Dashboard | `tb/` | **D** | none | CPI, hit rate, mispredicts live on Vbuddy |
| Instruction cache | IF | **D** | `ICACHE_EN` | fetch stalls with a slow `instr_mem` |
| L2 | `top.sv` | **D** | `L2_EN` | cycles at `LATENCY` 12 |

## Packages

| | Builds (in this order) | Writes the tests for | Diagram |
|---|---|---|---|
| **A** instruction set | amoadd decode (first, B needs it) → M extension → `binc` and the RMW sequencer | **D** | [package-A.svg](package-A.svg) |
| **B** top and dual-core | `core`/`top` split (first, everyone wires into `core.sv` after it) → dual-core → write buffer | **C** | [package-B.svg](package-B.svg) |
| **C** memory and predictor | arbiter → prefetcher → RAS → gshare | **A** | [package-C.svg](package-C.svg) |
| **D** Vbuddy and caches | Vbuddy + F1/PDF evidence (today) → dashboard → instruction cache → L2. After Mon 7: demo script, videos, README results table | **B** | [package-D.svg](package-D.svg) |

**Who writes whose tests: A → D → B → C → A**, the same cycle as Phase 2. Nobody signs off their own work.

**Who wires what into `top.sv` / `core.sv`:** each owner wires their own feature in, behind its switch, in **half a day** (Phase 2 allowed a whole day and did not need it). **B owns `top.sv` and `core.sv` and reviews every PR that changes them. A owns `control_unit`:** other packages ask A for decode changes instead of editing it.

## Timeline

![Timeline](timeline.svg)

| Day | A | B | C | D |
|---|---|---|---|---|
| **Wed 2** | amoadd decode | `core`/`top` split | arbiter | **Vbuddy testbench** |
| **Thu 3** | amoadd decode merged; M extension starts | **split merged by midday**; dual-core starts | arbiter; **tests amoadd decode** | Vbuddy F1/PDF evidence; **tests the split**; dashboard starts |
| **Fri 4** | M extension | dual-core; tests the arbiter | arbiter done; prefetcher starts; tests M | dashboard live; instruction cache starts |
| **Sat 5** | M merged; `binc` starts; tests the I-cache | dual-core; tests the prefetcher | prefetcher; tests M | instruction cache merged |
| **Sun 6** | `binc` | dual-core done; write buffer | RAS, then gshare | L2 |
| **Mon 7** | `binc` merged; tests L2 + dashboard | write buffer merged; tests RAS + gshare | gshare merged; tests `binc` | tests dual-core + write buffer |
| **Tue 8 → Fri 11** | evidence, statements | evidence, statements | evidence, statements | **leads** demo script, videos, README results table |

| Checkpoint | What must be true |
|---|---|
| **Wed 2** | The pipelined version is tagged. |
| **Thu 3** | Split merged. amoadd decode merged. Switch names, signal names and `Lock` agreed in [interfaces.md](interfaces.md). |
| **Fri 4** | Arbiter passes on its own; multiply works; dashboard shows live numbers. |
| **Sat 5** | **Go / no-go** for dual-core and for `binc` (else `lbux`). |
| **Sun 6** | Prefetcher, instruction cache and RAS merged. |
| **Mon 7** | **Freeze.** Everything merged and verified. |

Merge each feature as soon as it is finished. No more than one or two merges should be left for Monday.

## What could block someone

| # | Blocker | Who waits | Odds | Fallback |
|---|---|---|---|---|
| 1 | The memory interface changes under people | B, C, D | **solved** | M1–M3 already agreed (Phase 2). Every memory block uses the `main_mem` ports; the only addition is `Lock` (agree Thu 3) |
| 2 | Dual-core waits for the split, the caches and amoadd decode | B | medium | The split and amoadd decode are first. B tests dual-core with uncached memory first and plugs the caches in last |
| 3 | Dual-core not working by Monday | team grade | medium–high | Go / no-go Sat 5 night. No → it stays on its branch and is written up as partial work; B moves to the write buffer |
| 4 | `binc`'s read-modify-write clashes with the cache | A | medium | Switch to `lbux` (load from `rs1 + rs2`, no store). Decide Sat 5 |
| 5 | Prefetcher, write buffer and L2 all sit on the memory path | B, C, D | medium–high | Fixed order: L1 (+ prefetcher) → write buffer → arbiter → L2 → `main_mem`. Each block only touches its own file |
| 6 | Decoder merge conflicts | A, B | medium | A owns `control_unit` |
| 7 | The dashboard needs signals that do not exist yet | D | low | Start with wires that exist (stall, flush, miss, mispredict). New names agreed Thu 3 |

## If capacity runs short

Cut in this order and keep the rest:

1. L2
2. gshare
3. `binc` → `lbux` fallback
4. RAS
5. dual-core (go / no-go Sat 5)

**Never cut:** the Vbuddy F1 and PDF evidence, the regression passing at every merge, and the tagged pipelined version.

## How we test

1. **Regression, must stay green at every merge to `main`.** `cd repo/tb && ./doit.sh` (5 `verify.cpp` programs, 37 instruction tests, hazard and forwarding programs). Unit tests: `./doit.sh unit/<name>_tb.cpp`.
2. **Switch off = today.** With a feature's switch off, the benchmark numbers must equal today's. This proves the feature is cleanly isolated.
3. **Each feature has its own tests, written by the next package in the cycle.** The cases are on each package diagram:
   - **C tests A:** all 8 M instructions with negative operands; ÷0 and `INT_MIN ÷ −1`; a divide with forwarding and a load-use stall around it; `binc` keeps pdf at `a0 = 15363`; amoadd decode signals.
   - **A tests D:** instruction cache against a byte-array model; L2 gives the same `a0` at `LATENCY` 6 and 12; dashboard numbers equal the benchmark harness.
   - **D tests B:** the split leaves every test and benchmark number unchanged; two-core pdf gives the same `a0`; an amoadd shared counter ends correct; store-then-load to the same address through the write buffer; a full buffer stalls.
   - **B tests C:** arbiter with both cores asking at once (none lost, none starved, M1–M3 hold, `Lock` keeps the grant); demand miss during a prefetch; RAS more than 4 calls deep; gshare trace tests like `branch_predictor_tb`.
4. **New programs** go in `tb/asm/` with a `TEST_F` in a `top-<name>_tb.cpp`, as the brief suggests for extra instructions.

## Evidence we will show

The benchmark harness (D) gives **cycles until `a0` first holds its final value**, plus loads, misses, stores and mispredicts. Each row adds one feature to the row above it.

| Configuration | `1_addi_bne` | `5_pdf` gaussian | `5_pdf` triangle | misses / mispredicts |
|---|---|---|---|---|
| Phase 2: pipeline, slow memory, cache | 1278 | 288041 | 731265 | |
| + branch predictor (PR #46) | 772 | 256309 | 651451 | 0 / 2, 981 / 14, 2479 / 14 |
| + write buffer | | | | |
| + prefetcher | | | | |
| + L2 (`LATENCY` 12) | | | | |
| + RAS | | | | |
| + gshare | | | | |
| + `binc` (pdf rewritten) | | | | |
| + second core (two-core pdf) | | | | |

The arithmetic microbenchmarks use identical positive operands and write `a0` only once. Each measurement starts immediately after reset and ends on the first cycle with the expected result. Both programs then loop on the final instruction. These are simulated cycle counts for the complete programs, including operand setup and writeback.

| Operation | Final `a0` | RV32I software cycles | RV32M instruction cycles | Speedup |
|---|---:|---:|---:|---:|
| 12,345 × 987 | 12,184,515 | 77 (shift and add) | 9 (`mul`) | 8.56× |
| 12,184,515 ÷ 987 | 12,345 | 301 (binary long division) | 42 (`div`) | 7.17× |

Run `bash repo/tb/run_m_benchmark.sh` from the repository root. The runner checks that both software programs assemble for RV32I, runs them with `M_EN=0`, then runs all four programs with `M_EN=1`. Other feature switches keep their defaults. The software programs give the same result and cycle count in both configurations.

The demo evidence also includes one Vbuddy video per feature (off vs on), the F1 video and PDF plots for each tagged version.

### Measured effect of `binc` on the PDF loop

The two single-core runs use the same input files, cache and predictor. Each count ends when `a0` first reaches the expected result after reset. A separate byte-array reference checks all 256 backing-memory bins, including bin 255, which the display checksum skips. The measurement isolates the custom instruction from the other proposed Phase 3 optimisations. [Reproduce both distributions](../../../repo/tb/benchmark_binc.sh)

| CPU and program | Gaussian cycles (`a0 = 15363`) | Triangle cycles (`a0 = 39404`) |
|---|---:|---:|
| Original core split (`2b357df`), original program | 256,309 | 651,451 |
| Forwarded operands held across memory stalls, original program | 256,300 | 651,442 |
| Same repaired core, `BINC_EN=0`, original program | 256,300 | 651,442 |
| Same repaired core, `BINC_EN=1`, original program | 256,300 | 651,442 |
| Same repaired core, `BINC_EN=1`, rewritten program | 210,211 | 533,230 |

The rewritten loop executes five instructions per sample in place of eight. Across the same samples it saved **46,089 cycles (17.98%)** for Gaussian and **118,212 cycles (18.15%)** for triangle. The original program took the same number of cycles with either setting of `BINC_EN`. The nine-cycle change in the original program predates the custom instruction and was reproduced on the separate forwarding repair.

## Ground rules

- **`main` is always green.** Merge only when `./doit.sh` passes and the benchmark with the switch off matches today.
- **Tag the pipelined version now**, before the split changes `top.sv`: `git tag pipelined-cache-predictor 56e05ab && git push origin pipelined-cache-predictor` (D). The brief needs every version findable on a branch or tag.
- **One branch per feature**, merged through a PR.
- **Interfaces:** change a port only after agreeing it with the people on the other side, and update [interfaces.md](interfaces.md) in the same PR.
- **Done means** the regression passes, the feature has its tests (written by the next package), and its benchmark row is filled in.
- **Commit small and often.** The assessment checks commit history as evidence of individual contribution.

## Decisions (accepted Wed 2 Dec)

| # | Question | Decision | Owner |
|---|---|---|---|
| P1 | Does L2 also serve instructions? | No, data only. Each core keeps its own read-only `instr_mem` | D |
| P2 | Feature deadline | Mon 7 Dec, night | everyone |
| P3 | Write buffer | In, owned by B | B |
| P4 | When is `top` split into `core` + `top`? | Thu 3, before anyone else wires into `top` | B |
| P5 | Which atomic instruction? | `amoadd.w` only | A (decode) + B |
| P6 | How do cores share data without coherence? | Write-through L1s keep `main_mem` current; `0x000`–`0x0FF` skips the L1 for flags and counters | B |
| P7 | How does a core know its ID? | Parameter `HART_ID`; `regfile` resets `x4` (`tp`) to it | B |
| P8 | Where does the prefetcher live? | A one-line stream buffer in `refill_controller.sv`, so it never writes D's cache arrays | C |
| P9 | Custom instruction | `binc` (histogram increment), fallback `lbux` decided Sat 5 | A |
| P10 | Tests and wiring | Phase 2 cycle A → D → B → C → A; owners wire their own feature, B reviews | everyone |

## Not in this plan

- **Interrupts:** the lecturer advised against them (too messy).
- **Dual-issue superscalar:** replaced by dual-core, which reuses the core instead of reworking forwarding and hazards.
- **Backlog, only if everything above is merged early:** stride prefetcher, full MSI coherence, the full A extension (`lr`/`sc`, all `amo*`), hit-under-miss.
- Final-week items (top-level README owner, personal statements, AI Usage Declaration) stay in the [main plan](../README.md).

Diagram wrong or out of date? Open an issue and choose **Diagram error / change request**.
