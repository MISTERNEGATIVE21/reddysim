<div align="center">

<img src="assets/reddysim-banner.png" alt="REDDY SIM — Verilog Engine, Wave Viewer &amp; TUI written in Blood" width="100%">

# ⚡ REDDY SIM

> **Blood (Red) + Eddy current** — a standalone Verilog/SystemVerilog simulation engine, linter, code generator, **Surfer-style terminal waveform viewer**, and **interactive launcher TUI** written in [Blood](https://github.com/anomalyco/blood).

</div>

---

## Features

- **Interactive launcher TUI (`reddysim` / `reddysim tui`)** — browse `.v`, `.sv`, `.vcd`, and `.stim` files, filter by type, run lint/info/sim/codegen with a single key, and jump straight into waveforms.
- **Built-in Surfer-style waveform viewer (`reddysim wave`)** — zero-dependency terminal viewer using Blood's native `std.sys.Tty`.
  - Connected 1-bit digital traces (`▔`, `▁`, `╱`, `╲`, `┼`, `╳` for `X`/`Z`)
  - Diamond-edged multi-bit buses (`◆`, `═`) with centered inline value labels
  - Radix switching (`hex`, `dec`, `bin`, `sgn`), edge jumping (`n`/`p`), pan/zoom, live cursor readout, and marker **`Δt`** measurement
  - Opens **any** IEEE 1364 `.vcd` file (from Verilator, Icarus Verilog, Questa, Vivado, or REDDY SIM itself)
  - Auto-falls back to `--static` snapshot mode when piped or non-TTY
- **Verilog/SystemVerilog engine**
  - Lexer & recursive-descent parser: modules, ANSI/non-ANSI ports, `parameter`/`localparam`, `wire`/`reg`/`logic`/`integer`, `assign`, `always`/`always_ff`/`always_comb`, `if`/`else`, `case`/`default`/`endcase`, blocking (`=`) & non-blocking (`<=`), full operator precedence, bit/part-selects, `{...}` concat, `{N{...}}` replication, and hierarchical instantiations (named & positional).
  - Elaboration & static lint: hierarchy flattening, undeclared signal checks, multi-driver warnings, 3-color DFS combinational loop detection, and topological scheduling.
  - Built-in cycle-accurate simulator: combinational settling, `posedge`/`negedge`/level edge detection, two-phase non-blocking commit, stimulus scripts (`set`/`eval`/`tick`/`check`/`print`), and IEEE 1364 VCD dumping.
- **Verilator-style code generation**
  - `emit-c` — generates `V<top>.h`, `V<top>.c`, and `V<top>_main.c` (`V<top>_init` / `V<top>_eval`)
  - `compile` — generates C and compiles a native executable via `clang`
  - `emit-blood` — generates a standalone pure-Blood `V<top>.blood` simulation model

---

## Quick Start

Requires [Blood](https://github.com/anomalyco/blood) (`0.0.24`+) and Clang 16+.

```sh
git clone https://github.com/MISTERNEGATIVE21/reddysim.git
cd reddysim
blood test
blood build reddysim.main -o ./reddysim

# Launch the interactive TUI
./reddysim
```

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
└── examples/            # counter.v, alu.v, fsm_moore1011.v, fsm.stim, hier_adder.v, spi_shift.v
```

---

## Current Scope

REDDY SIM is a 2-state, up-to-64-bit synthesizable Verilog/SV engine built to explore EDA tooling in Blood (which is itself pre-alpha). It does not yet implement full IEEE 1800, 4-state X/Z simulation, unpacked memory arrays/`$readmemh`, `for`/`generate` loops, or full `always_ff`/`always_comb` lowering in `emit-blood`.

---

## License

MIT
