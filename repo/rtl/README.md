# RTL file authors

Who wrote each module or file in this folder, by team member.

### A · Ahsan Chaudhary

| File | Contribution |
| --- | --- |
| [`control_unit.sv`](control_unit.sv) | Extended Owais’s decoder for RV32I, pipeline control, RV32M, `amoadd.w` and `binc` (early arithmetic decode drafted by Codex) |
| [`sign_ext.sv`](sign_ext.sv) | Extended Owais’s immediate generator with U- and J-type formats (extensions drafted by Codex) |
| [`hazard_unit.sv`](hazard_unit.sv) | Original author. Operand forwarding, pipeline stalls and flushes (instruction-cache handling added by Ilyas) |
| [`redirect_unit.sv`](redirect_unit.sv) | Sole author. Redirect to the branch target or `PC+4` after a direction or target misprediction |
| [`held_operands.sv`](held_operands.sv) | Sole author. Saved both forwarded operands on the first stalled cycle for reuse when execution resumes |
| [`mul_div.sv`](mul_div.sv) | Sole author. Shared multiplier and 32-step restoring divider for all eight RV32M operations |
| [`rmw_unit.sv`](rmw_unit.sv) | Sole author. Read-modify-write sequencing for `binc` byte increments and `amoadd.w` word additions |
| [`id_ex.sv`](id_ex.sv), [`ex_mem.sv`](ex_mem.sv) | Added RV32M, `amoadd.w` and `binc` controls to Raunak’s registers, plus the EX/MEM flush during division |
| [`core.sv`](core.sv) | Wired in held operands, RV32M and `binc` with Codex. Passed atomic operands to MEM (dual-core routing by Raunak) |
| [`top.sv`](top.sv) | Widened immediate-select and ALU-control signals and passed `M_EN` and `BINC_EN` to the core |

### B · Raunak Chakraborty

| File | Contribution |
| --- | --- |
| [`write_buffer.sv`](write_buffer.sv) | Sole author. 4-entry FIFO write buffer with early store acknowledge and a bypass for `amoadd.w` (`WBUF_EN`) |
| [`instr_mem.sv`](instr_mem.sv) | Sole author. Phase 1 instruction memory: 4 KB at `0xBFC00000`, byte-addressed, loads `program.hex` |
| [`if_id.sv`](if_id.sv), [`id_ex.sv`](id_ex.sv), [`ex_mem.sv`](ex_mem.sv), [`mem_wb.sv`](mem_wb.sv) | Sole author. Pipeline stage registers, with enable and flush where each stage needs them |
| [`pc_top.sv`](pc_top.sv), [`mux4.sv`](mux4.sv) | Original author. PC register with reset and a 4-input next-PC mux (reworked by Owais for the pipeline) |
| [`core.sv`](core.sv), [`top.sv`](top.sv) | Pipelined top with all five stages and the hazard and redirect units, then the core/top split, the dual-core build (`N_CORES`), `amoadd.w` routing and the write buffer wiring (`WBUF_EN`) |
| [`regfile.sv`](regfile.sv) | Write bypass for a same-cycle read after write, and `x4` reset to `HART_ID` (original by Ilyas) |
| [`data_cache.sv`](data_cache.sv) | Added the uncached window for shared flags, `UNCACHED_WINDOW` (original by Ilyas) |


### C · Owais Darwesh

| File | Contribution |
| --- | --- |
| [`main_mem.sv`](main_mem.sv) | Sole author. Slow main memory with a `LATENCY` parameter, 128-bit line reads and word writes |
| [`refill_controller.sv`](refill_controller.sv) | Sole author. Link between the data cache and memory, with the next-line prefetcher (`PREFETCH_EN`) |
| [`branch_predictor.sv`](branch_predictor.sv) | Sole author. 16-entry BTB with 2-bit counters, return address stack (`RAS_EN`) and gshare (`GSHARE_EN`) |
| [`arbiter.sv`](arbiter.sv) | Sole author. Round-robin arbiter that lets two cores share one memory port, with `Lock` for `amoadd.w` |
| [`data_mem.sv`](data_mem.sv) | Sole author. Phase 1 data memory with byte, halfword and word access |
| [`pc_top.sv`](pc_top.sv) | Pipeline rework: fetch enable and three-way next-PC choice (original by Raunak) |
| [`core.sv`](core.sv), [`top.sv`](top.sv) | Wiring for the refill controller, prefetcher, return address stack and gshare switches; Phase 1 integration of `top.sv` |
| [`control_unit.sv`](control_unit.sv), [`sign_ext.sv`](sign_ext.sv) | First versions for the Lab 4 CPU (`addi`, `bne`), later extended by Ahsan |

### D · Ilyas Ourida

| File | Contribution |
| --- | --- |
| [`alu.sv`](alu.sv) | Sole author. All 10 ALU operations, started in Lab 4 |
| [`branch_unit.sv`](branch_unit.sv) | Sole author. One `BranchTaken` signal for all 6 branches |
| [`regfile.sv`](regfile.sv) | Original author (Lab 4): 2 reads, 1 write, `x0` always 0 (write bypass and `HART_ID` added by Raunak) |
| [`data_cache.sv`](data_cache.sv) | Original author. 2-way set-associative, write-through data cache with LRU replacement (uncached window added by Raunak) |
| [`instr_cache.sv`](instr_cache.sv) | Read-only instruction cache behind `ICACHE_EN`, built with Claude from my design and case tables, mostly from my data cache code |
| [`instr_mem_slow.sv`](instr_mem_slow.sv) | Instruction memory with a delay, so the instruction cache has something to hide, built with Claude |
| [`l2_cache.sv`](l2_cache.sv) | 16 KB 2-way L2 cache behind `L2_EN`, built with Claude from my data cache code; I fixed its reset style |
| [`hazard_unit.sv`](hazard_unit.sv) | Added the instruction cache stall and flush, built with Claude to my design (original by Ahsan) |
| [`core.sv`](core.sv), [`top.sv`](top.sv) | Wired in the instruction cache (from Claude's starting code) and the L2 behind their switches |

[Back to the team README](../../README.md#submission-documents)
