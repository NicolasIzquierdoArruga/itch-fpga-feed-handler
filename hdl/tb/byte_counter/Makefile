SIM ?= verilator
TOPLEVEL_LANG = verilog
VERILOG_SOURCES = $(abspath ../../rtl/byte_counter.sv)
COCOTB_TOPLEVEL = byte_counter
COCOTB_TEST_MODULES = test_byte_counter
EXTRA_ARGS += --trace --trace-fst --trace-structs
include $(shell cocotb-config --makefiles)/Makefile.sim
