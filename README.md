# University Course Enrollment System — Discrete-Event Simulation

C++17 engine (hand-written data structures) + a bilingual (Arabic/English) web portal that runs the
same engine in the browser through WebAssembly. Styled as a Horus University – Faculty of AI system
for a student project; sample data uses fictional students.

## Build & run (engine)

```bash
# Windows (g++ from WinLibs):   .\build.bat       # or: powershell -ExecutionPolicy Bypass -File build.ps1
# Linux / macOS / lab:          make             # or: cmake -B build && cmake --build build
build/enroll examples/demo_term.txt                       # asks: 1) Interactive  2) Silent
build/enroll examples/demo_term.txt -m interactive -s     # -s adds the per-student snapshot
build/enroll examples/demo_term.txt -m silent -o output.txt -t trace.json
```

| Option | Meaning |
|---|---|
| `-o FILE` | output log + summary (default `output.txt`) |
| `-m interactive\|silent` | mode (asked when omitted) |
| `-t FILE` | JSON replay of every timestep (optional) |
| `-n N` | upcoming events shown per step (default 5) |
| `-s` | per-student snapshot in interactive mode |
| `--no-color` | plain console |
| `--check` | verify every invariant after every event |

## Tests

```bash
python tests/run_tests.py
```
- `tests/ds_tests.cpp`: each data structure against a brute-force / STL oracle (randomised).
- `tests/cases/*.txt` + `tests/expected/*.log`: 7 scenarios whose expected logs were derived by hand.
- 60 random inputs (`tests/gen_random.py`) run with `--check`.
- WebAssembly parity: test cases, examples and 20 random inputs give the same `output.txt` as the native build.

## Web portal (same engine, compiled to WebAssembly)

```bash
build_wasm.bat                              # needs Emscripten (EMSDK, default %USERPROFILE%\tools\emsdk)
cd web && npm install && npm run dev        # http://localhost:5174 (via .claude/launch.json)
npm run build                               # static site in web/dist
```
- **Student portal**: pick a student, see the four checks for any section before registering;
  Register / Join waitlist / Drop / Swap send real `E`, `D`, `S` events to the engine.
- **Registrar**: capacity changes and closing send `O` / `X`; audit log; statistics; open `input.txt`,
  download `output.txt` (same bytes as the CLI).
- **Simulation lab**: any input file, interactive (step by step) or silent (output file).
- **How it works**: the brief's sample replayed as a story, the rules and the data structures.
- `engine/wasm/wasm_api.cpp` is the only bridge; `tests/wasm_parity.mjs` checks the WebAssembly
  output equals the native output (run by `tests/run_tests.py`).
- `?lang=en|ar` and `?theme=light|dark` override the saved choice.

## Data structures

| Component | Structure | Cost | File |
|---|---|---|---|
| Event queue | binary heap keyed (TS, file order) | push/pop O(log M) | `ds/PriorityQueue.h` |
| Prerequisites | directed graph, adjacency lists both ways; DFS cycle check, Kahn order | check O(deg), load O(V+E) | `ds/Digraph.h` |
| Section roster | hash set of SIDs (separate chaining) | O(1) avg | `ds/HashMap.h` |
| Waitlist | binary heap keyed (Level desc, TS asc, GPA desc, ticket) with lazy deletion | O(log W) | `Model.h` |
| Student schedule | AVL interval tree (max-end augmented) | insert/erase/overlap O(log k) | `ds/IntervalSet.h` |
| Completed courses | hash set | O(1) avg | `ds/HashMap.h` |
| Output log | dynamic array | O(1) append | `Simulator.h` |

Auto-promotion uses a worklist of "dirty" sections: a section is revisited when a seat opens in it, or when one of
its waitlisted students releases a seat elsewhere (and may now fit). This makes cascades exact without rescanning
every section after every event.

## Input assumptions (see DECISIONS.md)
- Course credit hours are not in the input format: every course is worth 3 credits (`kDefaultCredits`).
- Time slots are half-open `[start, end)`: `100 115` and `115 130` do not clash. `start-end` in one token also works.
- Prerequisites are checked on direct edges.
