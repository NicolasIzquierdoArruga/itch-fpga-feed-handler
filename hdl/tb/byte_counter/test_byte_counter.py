import cocotb
from cocotb.clock import Clock
from cocotb.triggers import RisingEdge, ClockCycles, FallingEdge

# Helpers
async def start_and_reset(dut):
    # 100 MHz clk
    Clock(dut.clk, 10, unit="ns").start()

    # RESET
    dut.rst.value = 1
    dut.in_valid.value = 0
    dut.in_last.value = 0
    await ClockCycles(dut.clk,5)
    await FallingEdge(dut.clk) # convention is to drive on falling edges
    dut.rst.value = 0





@cocotb.test()
async def table(dut):

    in_valid    =   [1, 1, 0, 1, 1, 1, 0] 
    in_last     =   [0, 0, 0, 1, 0, 0, 0]
    expected    =   [0, 1, 2, 2, 0, 1, 2] 

    await start_and_reset(dut)

    for i, (v, l, exp) in enumerate(zip(in_valid, in_last, expected, strict=True)):
        await FallingEdge(dut.clk)
        # check: byte_idx against exp, with i in the message
        got = dut.byte_idx.value.to_unsigned()
        assert got == exp, f"cycle {i}: byte_idx={got}, expected {exp}"
        # drive: in_valid and in_last for this cycle
        dut.in_valid.value = v
        dut.in_last.value = l

    await FallingEdge(dut.clk)
    got = dut.byte_idx.value.to_unsigned()
    assert got == 2, f"cycle 7: byte_idx={got}, expected 2"


    