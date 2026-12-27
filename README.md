<div align="center">

<img src="assets/reddysim-banner.png" alt="REDDY SIM — Verilog Engine, Wave Viewer &amp; TUI written in Blood" width="100%">

# ⚡ REDDY SIM

> **Blood (Red) + Eddy current** — a standalone Verilog/SystemVerilog simulation engine, linter, code generator, **Surfer-style terminal waveform viewer**, and **interactive launcher TUI** written in [Blood](https://github.com/anomalyco/blood).

</div>

---

## Features

- **Native Desktop GUI / IDE (`reddysim-gui`, Qt 6 Quick)** — modern GPU-accelerated Verilog/SystemVerilog IDE that drives the Blood `reddysim` engine directly and follows your live Omarchy theme:
  - File Explorer sidebar with live search, `ALL` / `RTL` / `VCD` / `STIM` filter pills, `RTL` / `VCD` / `STM` / `EXP` badges, **New File (`Ctrl+N`)** templates (`sv`, `tb`, `stim`, `expect`), and **Switch Workspace Folder (`Ctrl+O`)**
  - High-DPI interactive **Waveform Canvas** (wheel zoom at pointer, click-drag pan, click cursor, `Shift+Click` / right-click marker with live **`Δt`**, **`Ctrl+F` signal search/filter** for 440+ signal VCDs, per-signal radix toggle, edge jumping)
  - Integrated **Source Editor** with **theme-aware SystemVerilog-2023 syntax highlighting** (`SvHighlighter`), **line-number gutter** synced to `FontMetrics`, `● unsaved` indicator, line count, atomic `QSaveFile` save (`Ctrl+S`), and `Save & Wave` (`Ctrl+R`)
  - **Waves + Source Split View** (`Ctrl+\` or **Split** button) to edit RTL and inspect waveforms simultaneously
  - **Color-coded RichText Console** with `Clear`, one-click **`Generate .expect`** helper when a verification spec is missing, and colored `[PASS]` / `[FAIL]` / `[WARN]` / `DFF` / `Est. area` / `MEM` output
  - One-click toolbar actions: **▶ Wave**, **⚡ Run TB**, **✓ Lint** (`Ctrl+L`), **Synth** (`Ctrl+Shift+B`), **Verify** (`Ctrl+Shift+V`), **Info**, **Emit C**, **Emit Blood**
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

### Binary Installation (Linux x86_64 — recommended)

Install both the standalone `reddysim` CLI/TUI binary (only depends on `libc`) and the `reddysim-gui` Qt 6 Quick IDE (requires Qt 6 runtime: `qt6-base`, `qt6-declarative`, `qt6-svg` on Arch/Omarchy), desktop launcher, icons, and bundled examples into `~/.local`:

```sh
curl -fsSL https://raw.githubusercontent.com/MISTERNEGATIVE21/reddysim/main/install.sh | sh
```

Or download the release tarball from [Releases](https://github.com/MISTERNEGATIVE21/reddysim/releases) and run `./install.sh`:

```sh
# Custom prefix (e.g. /usr/local) or CLI-only without Qt 6
./install.sh --prefix /usr/local
./install.sh --no-gui

# Uninstall cleanly
./install.sh --uninstall
```

### Build from Source

Requires [Blood](https://github.com/anomalyco/blood) (`0.0.24`+), Clang 16+, CMake, Ninja, and Qt 6 dev headers (for the GUI).

```sh
git clone https://github.com/MISTERNEGATIVE21/reddysim.git
cd reddysim
blood test

# Build & install both binaries + desktop entry + examples to ~/.local
./install.sh --from-source

# Or build locally without installing
blood build reddysim.main -o ./reddysim
cd gui && cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build -j

# Launch the IDE on any Verilog / VCD file
reddysim-gui examples/fsm_moore1011.v
reddysim-gui path/to/tb_spi_master.vcd

# Or run the terminal TUI from any folder
reddysim

# Package a prebuilt release tarball (dist/reddysim-v<ver>-linux-x86_64.tar.gz + SHA256SUMS)
./scripts/package-release.sh
```

<div align="center">
<img src="assets/reddysim-gui.png" alt="REDDY SIM native Qt 6 Quick IDE in Split View showing waveforms and syntax-highlighted Verilog source" width="100%">
</div>

---

## IDE & TUI Controls

### Desktop IDE (`reddysim-gui`)

| Shortcut | Action |
|---|---|
| `Ctrl+N` | New file modal (`sv` / `tb` / `stim` / `expect` template) |
| `Ctrl+O` | Switch workspace folder |
| `Ctrl+R` | Save & simulate waveform |
| `Ctrl+Shift+B` | Synthesize RTL netlist & GE area report |
| `Ctrl+Shift+V` | Verify waveform against `.expect` |
| `Ctrl+L` | Run lint |
| `Ctrl+S` | Save source file atomically |
| `Ctrl+F` | Filter signals (Waves) or files (Source/Console) |
| `Ctrl+1 / 2 / 3` | Switch **Waves** / **Source** / **Console** |
| `Ctrl+\` | Toggle **Waves + Source** split view |
| `j / k`, `h / l`, `n / p`, `r`, `m`, `f`, `+ / -` | Signal navigation, cursor step, edge jump, radix, marker `Δt`, fit, zoom |
| `?` / `Ctrl+Q` | Shortcuts overlay / Quit |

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

# Synthesize RTL to cells (GE area, DFF/MUX/MEM counts, logic depth, structural Verilog netlist)
./reddysim synth examples/sync_fifo.sv --netlist sync_fifo_synth.v

# Verify a waveform (.vcd or live .v sim) against declarative .expect rules
./reddysim verify-wave examples/fsm_moore1011.v --stim examples/fsm.stim --expect examples/fsm_moore1011.expect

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
├── fourstate.blood      # IEEE 1800-2023 4-state (aval, bval) X/Z bit-plane engine
├── oop.blood            # OOP class inheritance & lightweight UVM phasing runtime
├── randomize.blood      # Constrained randomizer (rand/randc/Range/SumEq/Dist)
├── sva.blood            # Concurrent SVA temporal assertion engine (|->, |=>, ##N)
├── modport.blood        # Interface modport direction checker
├── dpi.blood            # DPI-C / VPI header & bridge generator
├── sched.blood          # Partitioned DAG multi-threaded mtask scheduler
├── wave.blood           # Surfer-style terminal waveform viewer
├── tui.blood            # Interactive launcher TUI
├── engine_tests.blood   # Unit & integration test suite
└── examples/            # counter.v, alu.v, fsm_moore1011.v, hier_adder.v, spi_shift.v, sync_fifo.sv, sv2023_tb.sv, sv2023_features.sv
```

---

## IEEE 1800-2023 Verification Subsystems

All 7 previously-deferred subsystems now have real, tested Blood implementations inside **REDDY SIM** (run `./reddysim verify` to see them live):

- **`fourstate.blood`** — IEEE 1800-2023 `(aval, bval)` 4-state bit-plane arithmetic (`0`/`1`/`X`/`Z`, dominant-0 AND, dominant-1 OR, `X` propagation on `+`/`-`/`^`, `==` returning `X`, exact `===`/`!==`, and 4-state ternary mux merging).
- **`oop.blood`** — SystemVerilog `class` single-inheritance runtime (`extends`, inherited field initialization) + lightweight **UVM** base hierarchy (`uvm_object`, `uvm_component`, `uvm_test`, `uvm_sequence_item`, reporting, `build_phase` → `connect_phase` → `run_phase` → `report_phase`).
- **`randomize.blood`** — Deterministic xorshift64\* constrained random solver supporting `rand`, cyclic `randc`, unary bound tightening, `Range`, `CmpConst`, cross-field `CmpVars`, `SumEq`, weighted `Dist`, and `UNSAT` detection.
- **`sva.blood`** — Concurrent SVA temporal assertion engine supporting `Always`, `Never`, `|->`, `|=>`, `|-> ##N`, and `disable iff` abort-on-reset with exact cycle failure reporting.
- **`modport.blood`** — `interface` + `modport` direction checker catching illegal writes to `input` ports and undeclared member accesses.
- **`dpi.blood`** — IEEE 1800-2023 DPI-C / VPI bridge emitter (`reddysim emit-dpi`) generating `svdpi_reddysim.h` (`s_vpi_vecval` + inline 4-state handle helpers) and `reddysim_dpi_bridge.c` (compiles cleanly under `clang -Wall -Wextra -Werror`).
- **`sched.blood`** — Verilator `--threads`-style partitioned DAG scheduler (`reddysim info --threads N`) computing BFS wavefront levels, balanced `mtask` partitions, max parallelism, and cross-thread cut edges.

- **`synth.blood`** — RTL synthesis engine (`reddysim synth`) lowering expressions, `always_comb`, `always_latch`, `always_ff`, and unpacked arrays into concrete logic cells (`DFF`, `LATCH`, `MUX`, `ADD`/`SUB`/`MUL`/`CMP`, `AND`/`OR`/`XOR`/`NOT`/`SHL`/`SHR`, `MEM`) with constant folding, algebraic simplification, 2-input NAND Gate Equivalent (GE) area estimate, logic depth, and structural Verilog netlist export (`--netlist`).
- **`tbverify.blood`** — Waveform & testbench verifier (`reddysim verify-wave`) checking any `.vcd` (or live `.v`/`.sv` sim) against declarative `.expect` rules (`at <t> expect`, `always`, `never_xz`, `eventually`, `transitions >= N`, `range ..`), plus automatic stuck-signal and `X`/`Z` hygiene scanning.

> **Honest scope note:** These modules provide clean, standalone, working cores for each subsystem rather than drop-in parity with commercial tools (e.g. Yosys/ABC technology mapping to PDK liberty files, full Accellera UVM library, industrial SMT constraint solver, dynamic `dlopen` DPI-C runtime calls inside `sim`, or OS worker-thread execution of `mtask`s).

---

## License

MIT
