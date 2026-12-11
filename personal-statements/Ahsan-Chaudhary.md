# Personal statement: Ahsan Chaudhary

Team 16 - GitHub: Kage347

## Introduction

I was responsible for Package A across all three versions of our RISC-V processor. I started with instruction decode in the single-cycle CPU, added hazard handling and branch recovery to the five-stage pipeline, then worked on arithmetic and memory instructions in the extended core.

## What I contributed

1. **Single-cycle decode.** I extended Owais’s Lab 4 decoder and immediate generator for our 37-instruction RV32I subset. For example, `LUI` writes the upper immediate directly to the destination register, while `AUIPC` adds the same immediate to the instruction’s PC. I also cross-tested byte-addressed data memory and all four write-back mux inputs.

   Proof: Commits [6849ba3](https://github.com/rchak07/Team16/commit/6849ba3fa15324060309c2d71377d0f1ed9bc86f), [f043877](https://github.com/rchak07/Team16/commit/f0438777889733ed0c7ffc6178d47f49b1e3e8a0), [fe9acc2](https://github.com/rchak07/Team16/commit/fe9acc2f06b2c5093965d91b9f474711d3115529); Pull Request [#13](https://github.com/rchak07/Team16/pull/13)<br><br>

2. **Pipeline control.** I added operand forwarding, load-use stalls and redirects to work with Owais’s predictor and Raunak’s datapath. If both memory and write-back hold a result for the same register, my logic forwards the memory-stage value because it comes from the more recent instruction. I added a standalone check for forwarding, stalls, flushes and redirects.

   Proof: Commits [634bdc4](https://github.com/rchak07/Team16/commit/634bdc43dd271281175e3ff904dc27783ed1f2d1), [f763684](https://github.com/rchak07/Team16/commit/f7636848457efcbb0802c5299c4407be85619da3); Pull Request [#33](https://github.com/rchak07/Team16/pull/33)<br><br>

3. **RV32M arithmetic.** I worked on all eight multiply, divide and remainder operations. I benchmarked complete programs using identical operands. Replacing software multiplication with `MUL` cut the cycle count from 77 to 9. Replacing software division with `DIV` cut it from 301 to 42.

   Proof: Commits [ac42dd0](https://github.com/rchak07/Team16/commit/ac42dd0b70bb01b012dfed513b6ae829fd638a12), [19f7469](https://github.com/rchak07/Team16/commit/19f74690a75036b118585d61ed3c11843e2a6909); Pull Request [#57](https://github.com/rchak07/Team16/pull/57)<br><br>

4. **Atomic and histogram instructions.** I added `amoadd.w` decode, passed its address and addend to the memory stage, and worked on the read-modify-write sequence shared with our custom `binc` instruction. The two instructions return different values. An atomic add returns the original word, while `binc` returns the updated histogram byte. Raunak integrated the dual-core atomic path.

   Proof: Commits [028bc92](https://github.com/rchak07/Team16/commit/028bc92539842fadb3825370484c8524b8adac08), [578fe72](https://github.com/rchak07/Team16/commit/578fe72210de7c9a2d1be79f819eb9a91725cad4); Pull Requests [#55](https://github.com/rchak07/Team16/pull/55), [#59](https://github.com/rchak07/Team16/pull/59)<br><br>

5. **Cross-testing and documentation.** I tested Ilyas’s instruction cache, L2 cache and dashboard counters in simulation. My L2 test cycled through three addresses competing for two places in one L1 set. At a 12-cycle memory latency, enabling L2 cut that program from 392 to 182 cycles. Both runs still had 24 L1 misses and returned `a0 = 248`. I also documented how to reproduce the team’s tests and benchmarks.

   Proof: Commit [84f3d25](https://github.com/rchak07/Team16/commit/84f3d250240b4a3940a688c4f86de67bd8db23f3); Pull Requests [#58](https://github.com/rchak07/Team16/pull/58), [#79](https://github.com/rchak07/Team16/pull/79), [Cross-test results](../repo/tb/integration/d-cross-tests.md)<br><br>

## Design decisions

- **Check the branch target as well as the direction.** A predictor can correctly say “taken” and still send fetch to the wrong address. My redirect logic flags either mismatch so the hazard unit can flush the younger instructions.
- **Give an older memory request priority over a divide.** The divider processes one bit per cycle. While it is busy, the pipeline holds execute and inserts bubbles into memory. If an older memory request is still waiting, its stage must keep its contents so the request can finish.

Proof: Commit [5da165d](https://github.com/rchak07/Team16/commit/5da165d7ee8eac9c895b82cee1f1b593312dc26c); Pull Request [#59](https://github.com/rchak07/Team16/pull/59), [Redirect unit](../repo/rtl/redirect_unit.sv)

## Mistakes and fixes

- **A stalled add returned 1 instead of 43.** A cold load held the add in execute. Meanwhile, the value 42 that it needed disappeared from write-back. I connected the operand-saving registers I had added earlier to the split core, so both forwarded values survived the stall. I checked `rs1` with a cold load and `rs2` with a write-through store. Both tests then returned 43. Proof: Commit [2ba1f5f](https://github.com/rchak07/Team16/commit/2ba1f5fdfe9e27070f815bf8677adc3c0c490a68); Pull Request [#56](https://github.com/rchak07/Team16/pull/56), [Regression tests](../repo/tb/tests/top-held-operands_tb.cpp)
- **My first cache tests used an outdated interface.** They failed to build against Ilyas’s ports and assumed support for misaligned accesses. I updated the port names and checked aligned accesses against the agreed refill interface. Later, when Ilyas asked to keep the Vbuddy dashboard close to the lab code, I moved my counters into a separate simulation probe. He could run the hardware demo, and I could check the counts independently. Proof: Commits [45a2e67](https://github.com/rchak07/Team16/commit/45a2e67cd8d18a3a98e6f0e8e72dc9e770dc6d97), [1c8e082](https://github.com/rchak07/Team16/commit/1c8e082e05b9c38c04ab0b1c53f5bc532b684324); Pull Requests [#54](https://github.com/rchak07/Team16/pull/54), [#64](https://github.com/rchak07/Team16/pull/64)

## What I learned

- **A correct checksum can hide a wrong result.** The display loop skips bin 255, and errors in two other bins can cancel out. I checked all 256 bins against an independent reference for both the Gaussian and triangle inputs. Every bin matched. Proof: Commit [c6a777d](https://github.com/rchak07/Team16/commit/c6a777d0ed5c74baf05a60baab38ab68a72f4126)
- **Measure the instruction separately from the hardware switch.** The original Gaussian program took 256,300 cycles with `binc` enabled or disabled. Rewriting its inner loop from eight instructions to five brought it down to 210,211. With the write buffer off, the savings were 17.98% for Gaussian and 18.15% for triangle. With the buffer on, the original Gaussian loop was faster because `binc` stores bypass the buffer. Proof: [Isolated measurements](../docs/plan/phase3/README.md#measured-effect-of-binc-on-the-pdf-loop), [Write-buffer comparison](../docs/plan/phase3/README.md#evidence-we-will-show)

## What I'd do differently

- I would run one agreed transaction on the shared branch before expanding a cross-test. For the cache, one aligned read that missed, waited for a refill and returned the expected word would have exposed the interface mismatch early and given Ilyas something small to review.
- I’d send Ilyas the commit and command for that test so either of us could rerun it after a port change.

## Reflection

The stalled add changed how I read a pipeline trace. I used to follow the instruction and check that it stayed in execute. Now I also trace where each operand comes from and whether it is still available on the cycle execution resumes. In this case, the add was still there, but write-back had already moved past the value 42. Reducing the failure to three instructions gave me a regression test I could rerun after any change to forwarding or stalls.

[My AI declaration](../ai-declaration/README.md#a--ahsan-chaudhary)
