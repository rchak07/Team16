/*
 *  Tests for A's hazard_unit: forwarding, load-use stall, mispredict flush,
 *  memory stall and their priority order. Written by C (test cycle C -> A).
 */

#include "base_testbench.h"

unsigned int ticks = 0;

class HazardUnitTestbench : public BaseTestbench
{
protected:
    // every input starts at 0: no hazards, nothing to forward
    void initializeInputs() override
    {
        top->Rs1D = 0;
        top->Rs2D = 0;
        top->Rs1E = 0;
        top->Rs2E = 0;
        top->RdE = 0;
        top->MemReadE = 0;
        top->RdM = 0;
        top->RegWriteM = 0;
        top->RdW = 0;
        top->RegWriteW = 0;
        top->MispredictE = 0;
        top->MemBusyM = 0;
    }
};

TEST_F(HazardUnitTestbench, ForwardFromMem)
{
    // the instruction in MEM writes x5, the instruction in EX reads x5 as rs1
    top->RegWriteM = 1;
    top->RdM = 5;
    top->Rs1E = 5;
    top->eval();
    EXPECT_EQ(top->ForwardAE, 0b10);   // 2-bit code, write it like 0b00

    // same again, but MEM writes x0 and EX reads x0: x0 is never forwarded
    top->RdM = 0;
    top->Rs1E = 0;
    top->eval();
    EXPECT_EQ(top->ForwardAE, 0b00);
}

TEST_F(HazardUnitTestbench, ForwardFromWbAndMemWins)
{
    // the instruction in WB writes x7, EX reads x7 as rs1, MEM is not writing
    top->RegWriteW = 1;
    top->RdW = 7;
    top->Rs1E = 7;
    top->eval();
    EXPECT_EQ(top->ForwardAE, 0b01);

    // now MEM ALSO writes x7: two older instructions both wrote x7
    top->RegWriteM = 1;
    top->RdM = 7;
    top->eval();
    EXPECT_EQ(top->ForwardAE, 0b10);   // which one is the newer x7?
}

TEST_F(HazardUnitTestbench, NoRegWriteAndRs2)
{
    // MEM's instruction is a store (sw): its rd field happens to be 9, but it writes no register
    top->RegWriteM = 0;
    top->RdM = 9;
    top->Rs1E = 9;
    top->eval();
    EXPECT_EQ(top->ForwardAE, 0b00);

    // now MEM really writes x9, and EX reads x9 as rs2 (not rs1)
    top->RegWriteM = 1;
    top->Rs1E = 0;
    top->Rs2E = 9;
    top->eval();
    EXPECT_EQ(top->ForwardAE, 0b00);
    EXPECT_EQ(top->ForwardBE, 0b10);
}

TEST_F(HazardUnitTestbench, LoadUse)
{
    // lw x4 is in EX, the instruction in ID reads x4 as rs1
    top->MemReadE = 1;
    top->RdE = 4;
    top->Rs1D = 4;
    top->eval();
    EXPECT_EQ(top->StallF, 1);
    EXPECT_EQ(top->StallD, 1);
    EXPECT_EQ(top->FlushE, 1);

    // same, but ID reads x4 as rs2 instead
    top->Rs1D = 0;
    top->Rs2D = 4;
    top->eval();
    EXPECT_EQ(top->StallF, 1);

    // the instruction in EX is NOT a load (e.g. add x4): forwarding handles it, no stall
    top->MemReadE = 0;
    top->eval();
    EXPECT_EQ(top->StallF, 0);
    EXPECT_EQ(top->FlushE, 0);
}

TEST_F(HazardUnitTestbench, MispredictAndMemBusy)
{
    // a mispredict on its own
    top->MispredictE = 1;
    top->eval();
    EXPECT_EQ(top->FlushD, 1);
    EXPECT_EQ(top->FlushE, 1);
    EXPECT_EQ(top->StallF, 0);

    // a cache miss on its own
    top->MispredictE = 0;
    top->MemBusyM = 1;
    top->eval();
    EXPECT_EQ(top->StallF, 1);
    EXPECT_EQ(top->StallM, 1);
    EXPECT_EQ(top->FlushW, 1);
    EXPECT_EQ(top->FlushE, 0);
}

TEST_F(HazardUnitTestbench, Priority)
{
    // mispredict AND cache busy in the same cycle: the top box wins
    top->MispredictE = 1;
    top->MemBusyM = 1;
    top->eval();
    EXPECT_EQ(top->StallF, 1);
    EXPECT_EQ(top->FlushD, 0);   // does the flush happen yet?
    EXPECT_EQ(top->FlushE, 0);

    // mispredict AND load-use (cache not busy): which box is higher?
    top->MemBusyM = 0;
    top->MemReadE = 1;
    top->RdE = 4;
    top->Rs1D = 4;
    top->eval();
    EXPECT_EQ(top->StallF, 0);   // is the stall still needed?
    EXPECT_EQ(top->FlushD, 1);
    EXPECT_EQ(top->FlushE, 1);

    // load into x0 never stalls (mispredict off)
    top->MispredictE = 0;
    top->RdE = 0;
    top->Rs1D = 0;
    top->eval();
    EXPECT_EQ(top->StallF, 0);
}