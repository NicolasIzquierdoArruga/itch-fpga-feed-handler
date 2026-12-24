SIM ?= verilator
TOPLEVEL_LANG = verilog
VERILOG_SOURCES = $(abspath ../../rtl/framer.sv)
COCOTB_TOPLEVEL = framer
COCOTB_TEST_MODULES = test_framer
EXTRA_ARGS += --trace --trace-fst --trace-structs
include $(shell cocotb-config --makefiles)/Makefile.sim
