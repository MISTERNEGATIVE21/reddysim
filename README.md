<div align="center">

<img src="assets/reddysim-banner.png" alt="REDDY SIM — Verilog Engine, Wave Viewer &amp; TUI written in Blood" width="100%">

# ⚡ REDDY SIM

> **Blood (Red) + Eddy current** — a standalone Verilog/SystemVerilog simulation engine, linter, code generator, **Surfer-style terminal waveform viewer**, and **interactive launcher TUI** written in [Blood](https://github.com/anomalyco/blood).

</div>

---

## Features

- **Native Desktop GUI (`reddysim-gui`, Qt 6 Quick)** — modern GPU-accelerated desktop app that drives the Blood `reddysim` engine directly and follows your live Omarchy theme:
  - File Explorer sidebar with live search & `ALL` / `RTL` / `VCD` / `STIM` filter pills
  - High-DPI interactive **Waveform Canvas** (wheel zoom at pointer, click-drag pan, click cursor, `Shift+Click` / right-click marker with live **`Δt`**, **`Ctrl+F` signal search/filter** for 440+ signal VCDs, per-signal radix toggle, edge jumping)
  - Integrated **Source Editor** (`Ctrl+S` atomic save, `Save & Wave`) and **Console** output tab
  - One-click toolbar actions: **▶ Wave**, **⚡ Run TB**, **✓ Lint**, **Info**, **Emit C**, **Emit Blood**
- **Interactive launcher TUI (`reddysim` / `reddysim tui`)** — browse `.v`, `.sv`, `.vcd`, and `.stim` files, filter by type, run lint/info/sim/codegen with a single key, and jump straight into waveforms.
- **Built-in Surfer-style waveform viewer (`reddysim wave`)** — zero-dependency terminal viewer using Blood's native `std.sys.Tty`.
  - Connected 1-bit digital traces (`▔`, `▁`, `╱`, `╲`, `┼`, `╳` for `X`/`Z`)
  - Diamond-edged multi-bit buses (`◆`, `═`) with centered inline value labels
  - Radix switching (`hex`, `dec`, `bin`, `sgn`), edge jumping (`n`/`p`), pan/zoom, live cursor readout, and marker **`Δt`** measurement
  - Opens **any** IEEE 1364 `.vcd` file (from Verilator, Icarus Verilog, Questa, Vivado, or REDDY SIM itself)
  - Auto-falls back to `--static` snapshot mode when piped or non-TTY
- **Verilog / IEEE 1800-2023 SystemVerilog engine**
  - **Preprocessor (`preproc.blood`, Clause 22):** `` `define `` (object & function-like macros), `` `undef ``, nested `` `ifdef ``/`` `ifndef ``/`` `elsif ``/`` `else ``/`` `endif ``, `` `include `` with `-I DIR`, `-D NAME[=VAL]`, and line continuations `\`.
  - **Lexer & Parser (Clauses 6, 9–13, 16, 20–21, 26–27):** modules, `package`/`endpackage`/`import`, `interface`/`endinterface`, `function`/`endfunction`/`return` (with live evaluation!), `genvar`/`generate` (`for` loop unrolling & `if` branches), ANSI/non-ANSI ports, `parameter`/`localparam`, `typedef enum` (global & local), SV types (`logic`, `bit`, `byte`, `int`, `shortint`, `longint`, `integer`), unpacked memory arrays (`logic [7:0] mem [0:DEPTH-1]`), `assign`, `always`/`always_ff`/`always_comb`/`always_latch`/`initial`, `if`/`else`, `case`/`casez`/`casex` (real `?`/`z`/`x` wildcard matching!), `unique`/`priority`, `for`/`while`/`repeat`, compound ops (`+=`, `-=`, `&=`, `|=`, `^=`, `++`, `--`), `===`/`!==`, `**`, `~^`/`^~`, reductions (`&`, `|`, `^`, `~&`, `~|`, `~^`), indexed part-select (`[base +: width]` / `[base -: width]`), `{...}` concat, `{N{...}}` replication, immediate `assert`, `$clog2`, `$signed`/`$unsigned`, `$readmemh`/`$readmemb`, `$dumpfile`, `$display`/`$write`/`$info`/`$warning`/`$error`/`$fatal`/`$finish`, and hierarchical instantiations.
  - **Elaboration & static lint:** hierarchy flattening, constant folding (`$clog2`, `**`, params), undeclared signal checks, multi-driver warnings, 3-color DFS combinational loop detection, and topological scheduling.
  - **Simulator & testbench runner:** cycle-accurate combinational settling, `posedge`/`negedge`/level edge detection, two-phase non-blocking commit (including array elements), `initial` block execution (`reddysim run`), assertions counter, stimulus scripts (`set`/`eval`/`tick`/`check`/`print`), and IEEE 1364 VCD dumping.
- **Verilator-style code generation**
  - `emit-c` — generates `V<top>.h`, `V<top>.c`, and `V<top>_main.c` (`V<top>_init` / `V<top>_eval`)
  - `compile` — generates C and compiles a native executable via `clang`
  - `emit-blood` — generates a standalone pure-Blood `V<top>.blood` simulation model with full `always_comb` and `always_ff` (two-phase NBA shadow struct + edge detection) lowering

---

## Quick Start

Requires [Blood](https://github.com/anomalyco/blood) (`0.0.24`+) and Clang 16+.

```sh
git clone https://github.com/MISTERNEGATIVE21/reddysim.git
cd reddysim
blood test
blood build reddysim.main -o ./reddysim

# Build & launch the native Qt 6 Quick desktop GUI
cd gui
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build -j
./build/reddysim-gui

# Or open any Verilog / VCD file directly in the GUI
./build/reddysim-gui ../examples/fsm_moore1011.v
./build/reddysim-gui path/to/tb_spi_master.vcd

# Or run the terminal TUI from the project root
cd .. && ./reddysim
```

<div align="center">
<img src="assets/reddysim-gui.png" alt="REDDY SIM native Qt 6 Quick GUI rendering a 440-signal SPI master VCD" width="100%">
</div>

---

## Interactive TUI Controls

### Launcher TUI (`./reddysim`)

| Key | Action |
|---|---|
| `j` / `k` or `↑` / `↓` | Select file |
| `J` / `K` | Scroll right-hand output pane |
| `Enter` / `w` | Open **Waveform Viewer** (`.vcd` directly, or simulates `.v`/`.sv`) |
| `l` | Lint selected Verilog file |
| `i` | Show flattened hierarchy, ports, signals, clocks & schedule |
| `s` | Run simulation (auto-uses matching `.stim` if present) |
| `c` | Emit Verilator-style C model into `obj_reddysim/` |
| `b` | Emit pure Blood model (`V<top>.blood`) |
| `Tab` | Cycle file filter (`ALL` → `RTL` → `VCD` → `STIM`) |
| `r` | Rescan directories |
| `q` / `Esc` | Quit |

### Waveform Viewer (`./reddysim wave ...`)

| Key | Action |
|---|---|
| `j` / `k` or `↑` / `↓` | Select signal |
| `h` / `l` or `←` / `→` | Step cursor left / right |
| `H` / `L` | Pan viewport left / right |
| `+` / `=` / `-` | Zoom in / out |
| `f` | Fit full trace to screen |
| `n` / `p` | Jump to **next / previous edge** of selected signal |
| `r` | Cycle radix (`hex` → `dec` → `bin` → `sgn`) |
| `m` | Place/toggle marker & display **`Δt`** |
| `g` / `G` | Jump to start / end |
| `q` / `Esc` | Quit (restores terminal) |

---

## CLI Usage

```sh
# Interactive launcher TUI
./reddysim

# Run a self-checking IEEE 1800-2023 SystemVerilog testbench
./reddysim run examples/sv2023_tb.sv

# Lint with preprocessor defines & include paths (Verilator-style --lint-only also works)
./reddysim lint -I include -D DEBUG=1 examples/sync_fifo.sv

# Lint & check combinational loops
./reddysim lint examples/hier_adder.v

# Inspect flattened hierarchy & topological schedule
./reddysim info examples/hier_adder.v

# Run simulation with stimulus script and dump VCD
./reddysim sim examples/fsm_moore1011.v --stim examples/fsm.stim --vcd fsm.vcd

# Simulate and open the waveform viewer immediately
./reddysim sim examples/counter.v --cycles 20 --wave

# Open any external VCD file (Verilator, Icarus, Questa, Vivado, etc.)
./reddysim wave path/to/design.vcd

# Render a non-interactive Unicode snapshot (safe for pipes/logs)
./reddysim wave examples/fsm_moore1011.v --stim examples/fsm.stim --static --width 100

# Generate Verilator-style C model or compile native executable
./reddysim emit-c examples/counter.v -o obj_counter
./reddysim compile examples/counter.v --cycles 16 -o ./Vcounter_sim

# Generate pure Blood model
./reddysim emit-blood examples/hier_adder.v -o Vripple_adder4.blood
```

---

## Project Structure

```text
reddysim/
├── package.blood        # Blood package manifest
├── main.blood           # CLI dispatcher & TUI entrypoint
├── preproc.blood        # IEEE 1800-2023 Clause 22 preprocessor (`define, `ifdef, `include)
├── ast.blood            # Arena-indexed AST, literals, diagnostics
├── lexer.blood          # Verilog/SystemVerilog lexer
├── parser.blood         # Recursive-descent parser
├── elab.blood           # Hierarchy flattening, lint, loop detection, topo scheduler
├── sim.blood            # Cycle-accurate simulator, stimulus runner, VCD dumper
├── codegen.blood        # C and Blood code generators
├── vcd.blood            # IEEE 1364 VCD parser & radix formatter
├── wave.blood           # Surfer-style terminal waveform viewer
├── tui.blood            # Interactive launcher TUI
├── engine_tests.blood   # Unit & integration test suite
└── examples/            # counter.v, alu.v, fsm_moore1011.v, hier_adder.v, spi_shift.v, sync_fifo.sv, sv2023_tb.sv, sv2023_features.sv
```

---

## IEEE 1800-2023 Status & Honest Scope

REDDY SIM is grounded in **IEEE Std 1800-2023** and its SV-2023 examples are cross-checked against `verilator 5.054 --lint-only -Wall`. It implements the core **2-state, up-to-64-bit synthesizable RTL + lightweight testbench subset** (preprocessor, `typedef enum`, unpacked arrays, `$clog2`, `always_ff`/`always_comb`/`initial`, `for`/`while`/`repeat`, immediate `assert`, `$display`/`$finish`, indexed part-selects, reductions, `**`, compound assignments, hierarchy flattening, loop detection, C/Blood codegen, VCD viewer, and interactive TUI).

**Not yet implemented** (IEEE 1800-2023 full spec / full Verilator parity is multi-hundred-thousand-LOC territory): full 4-state `X`/`Z` bit-plane arithmetic simulation (VCD viewer & `casez`/`casex` wildcards are supported), `class`/OOP & UVM, constrained randomization (`rand`/`constraint`), concurrent SVA properties/sequences, `modport` direction checking, DPI-C/VPI, and multi-threaded partitioned scheduling.

---

## License

MIT
