# Hardware-accelerated ITCH 5.0 market data feed handler

A market data feed handler that decodes real Nasdaq TotalView-ITCH 5.0 messages in
hardware (SystemVerilog, then VHDL). It is verified bit-exactly against a C++ reference
model, and its latency is measured in clock cycles per message.

> **Status: work in progress.** Step 1 (the C++ reference parser and the golden test
> vectors) is complete. Step 2 (the SystemVerilog parser) is in progress: the Verilator +
> cocotb toolchain is set up, and the parser RTL is not written yet.

## Roadmap

| # | Step | Status |
|---|------|--------|
| 1 | C++ ITCH 5.0 parser for Add Order (A), Order Executed (E), Order Cancel (X) and Order Delete (D); golden test vectors for one symbol | ✅ Done |
| 2 | HDL parser in SystemVerilog: 8-bit data + valid byte stream in, decoded fields + valid pulse out, simulated with Verilator | ⏳ In progress |
| 3 | cocotb testbench streaming the real messages and comparing them bit-exactly against the C++ golden output | Planned |
| 4 | Documentation: block diagram, test instructions, cycles-per-message figure | Planned |
| 5 | Port to VHDL (GHDL) with the same ports and the same testbench | Planned |
| 6 | Extensions: top-of-book tracker; Vivado synthesis (Fmax, resources), scripted in non-project mode with a version-controlled `build.tcl` and `.xdc` constraints so the results are reproducible; C++ latency percentiles; Eurex EOBI; physical board; Ethernet/UDP input | Later |

## Step 1: C++ reference parser

### Design
- **Two separate layers.** `main` reads the 2-byte big-endian length prefix and then the
  whole message into a buffer. `decode()` works only on that buffer and knows nothing
  about files, so the same decoder can be reused for memory-mapped input and for latency
  benchmarks.
- **The spec is the only source for offsets.** Every field offset and message length is a
  named `constexpr` in `CParser/itch.hpp`, checked against the ITCH 5.0 specification in
  `docs/`. The same names will be mirrored in the HDL packages.
- **Explicit big-endian loads.** Fields are read with shift-based helpers
  (`read_be16/32/48/64`) on `const uint8_t*`. The code never casts the buffer onto a packed
  struct, so there are no alignment, padding or host-endianness assumptions.
- **Validate before reading.** `decode()` checks the message type and its exact length
  before it reads any field, so it never reads past the message. Unknown types and
  messages with the wrong length are rejected.
- **One flat output struct.** `ItchMessage` holds the fields of all four message types and
  mirrors the future HDL output ports. Fields that don't apply to a message type are zero,
  so the outputs can be compared bit-exactly.
- **Prices are integers** with 4 implied decimals. No floating point is used anywhere.

### Verification
On a 100 MB slice of Nasdaq's 30 October 2019 sample file (04:00–06:26):

| Check | Result |
|---|---|
| A/E/X/D messages decoded | 3,061,774 |
| Other message types skipped by length | 374,300 |
| Truncated last message (cut by the slice) | Detected and reported cleanly |
| AddressSanitizer + UndefinedBehaviorSanitizer | Clean |
| Hand-check of one message per type against a hex dump | Matches |

The golden vectors below were also checked with an independent Python decoder, written by
the AI during a review and not part of the repository. It matched `TOT.csv` on all 119,513
messages and all 12 fields.

### Golden test vectors
These are for the symbol **TOT** (Stock Locate 7876, confirmed from its Stock Directory
message). They are filtered by locate code, because E, X and D messages don't carry the
symbol.

| File | Contents |
|---|---|
| `files/TOT.bin` | The 119,513 raw TOT messages in the original `[2-byte length][message]` framing (3,400,685 bytes). This is the HDL testbench input. |
| `files/TOT.csv` | The expected decoded output: one row per message, in the same order, with all 12 fields as unsigned integers. |

Message mix: 45,820 A, 45,746 D, 27,924 X, 23 E. The slice is pre-market, so executions
are rare.

Round trip: feeding `TOT.bin` back into the parser gives 119,513 messages parsed and
0 skipped.

Known coverage gaps, to be closed in step 3:
- `TOT.bin` contains only A/E/X/D messages, so skipping other message types is never
  tested. Planned: add a slice of the original file with all message types.
- High bits are never exercised: the largest order reference uses 22 of its 64 bits and
  the largest match number 15 of 64. Planned: add random messages that use every bit.

## Build and run

```bash
g++ -std=c++20 -O2 -Wall -Wextra -o build/itch_parser CParser/parser.cpp CParser/itch.cpp
./build/itch_parser <itch_file> <out.bin> <out.csv>
```

The raw Nasdaq data (`data/`) is not in the repository because of its size. The test
vectors in `files/` are committed, so the HDL steps can be reproduced without it.

### Python environment

The HDL testbenches use cocotb. After cloning, create the environment once from the repo
root:

```bash
python -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
```

## Repository layout

```
CParser/          C++ reference parser (itch.hpp: offsets, struct and helpers; itch.cpp: decode; parser.cpp: main)
files/            Golden test vectors for TOT
docs/             Nasdaq TotalView-ITCH 5.0 specification
hdl/              SystemVerilog parser (rtl/) and cocotb testbench (tb/), in progress
requirements.txt  Python packages for the cocotb testbench
```

## AI usage

This project is a learning exercise, and I need to be able to explain every line of it.
I use an AI assistant (Claude Code) as a **mentor and reviewer, not as a code generator**.

**What the AI does**
- **Explains design reasoning before I write code:** for example, why to read a whole
  message before decoding, or why to validate a message before reading its fields.
- **Explains C++ features by comparison with C**, which I know better: references,
  `constexpr`, function overloading, `std::array`, streams.
- **Reviews the code I write**, looking for the problems an interviewer would catch:
  buffer overruns, undefined behaviour, signed/unsigned and endianness mistakes, and
  copy-paste errors.
- **Runs checks during reviews:** builds with extra warnings, sanitizer runs, small
  throwaway test harnesses, and hand-checks of decoded fields against hex dumps.
- **Writes small boilerplate and documentation** when I ask: for example, converting the
  constants in `itch.hpp` from field lengths to field offsets (checked against the
  spec's tables), and drafting this README.
- **Helped set up the HDL toolchain** (Verilator and cocotb), wrote the cocotb Makefile
  boilerplate and a SystemVerilog cheatsheet with example snippets, and proposed the
  specification of the first block (`byte_counter`). All committed RTL is still written
  by me.

**What I do**
- I write all of the parsing logic (`decode`, the read loop, the filtering and the
  output files) and all of the hardware logic.
- I decide on the design and fix the bugs the reviews find.

**Ground rules**
- The Nasdaq ITCH 5.0 specification in `docs/` is the only authority for field offsets,
  sizes and endianness. Nothing is taken from the AI's memory.
- No AI-generated parsing or HDL logic is committed.
- Every result is checked against real data. The golden vectors are verified by message
  counts, a round trip through the parser and hand-decoded hex dumps, not by trusting
  either my code or the AI.
