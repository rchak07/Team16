/*
 *  Benchmark: cycles until a0 first holds its final value
 *  (evidence tables in docs/plan/phase2/README.md and docs/plan/phase3/README.md)
 */

#include <iostream>

#include "cpu_testbench.h"
#include "Vdut___024root.h" // lets the test read wires inside top and core0

#define CYCLES 3000000

class BenchmarkTestbench : public CpuTestbench
{
protected:
    int loads = 0;
    int misses = 0;
    int stores = 0;
    int mispredicts = 0;

    // run the program and return the cycle a0 last changed
    int cyclesToResult()
    {
        int lastChange = 0;
        int loadsSoFar = 0;
        int missesSoFar = 0;
        int storesSoFar = 0;
        int mispredictsSoFar = 0;
        uint32_t last = top_->a0;
        for (int i = 1; i <= CYCLES; i++)
        {
            runSimulation(1);
            // a load finishes when it isn't waiting for a line
            if (top_->rootp->top__DOT__core0__DOT__MemReadM && !top_->rootp->top__DOT__ReadReq)
                loadsSoFar++;
            if (top_->rootp->top__DOT__ReadDone) // one line fetched = one miss
                missesSoFar++;
            if (top_->rootp->top__DOT__WriteDone) // a store has reached main_mem
                storesSoFar++;
            // MispredictE stays high while E is stalled so only count it once
            if (top_->rootp->top__DOT__core0__DOT__MispredictE && !top_->rootp->top__DOT__core0__DOT__MemBusyM)
                mispredictsSoFar++;
            if (top_->a0 != last)
            {
                last = top_->a0;
                lastChange = i;
                loads = loadsSoFar;
                misses = missesSoFar;
                stores = storesSoFar;
                mispredicts = mispredictsSoFar;
            }
        }
        return lastChange;
    }
};

TEST_F(BenchmarkTestbench, AddiBne)
{
    setupTest("1_addi_bne");
    initSimulation();
    int cycles = cyclesToResult();
    std::cout << "BENCH 1_addi_bne " << cycles << " cycles, " << loads << " loads, " << misses << " misses, " << stores << " stores, " << mispredicts << " mispredicts" << std::endl;
    EXPECT_EQ(top_->a0, 254u);
}

TEST_F(BenchmarkTestbench, PdfGaussian)
{
    setupTest("5_pdf");
    setData("reference/gaussian.mem");
    initSimulation();
    int cycles = cyclesToResult();
    std::cout << "BENCH 5_pdf gaussian " << cycles << " cycles, " << loads << " loads, " << misses << " misses, " << stores << " stores, " << mispredicts << " mispredicts" << std::endl;
    EXPECT_EQ(top_->a0, 15363u);
}

TEST_F(BenchmarkTestbench, PdfTriangle)
{
    setupTest("5_pdf");
    setData("reference/triangle.mem");
    initSimulation();
    int cycles = cyclesToResult();
    std::cout << "BENCH 5_pdf triangle " << cycles << " cycles, " << loads << " loads, " << misses << " misses, " << stores << " stores, " << mispredicts << " mispredicts" << std::endl;
    EXPECT_EQ(top_->a0, 39404u);
}