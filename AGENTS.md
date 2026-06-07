# AGENTS.md

## Environment Setup

```bash
# source Geant 4 environment
source $GEANT4_PREFIX/bin/geant4.sh

# Configure and build
cmake -B build .

# For LSP support, symlink compile_commands.json to project root
ln -s $PROJECT_ROOT/build/compile_commands.json $PROJECT_ROOT/compile_commands.json
```

## Build

```bash
cmake --build build
```

## Run

```bash
./build/g4                  # GUI mode (interactive visualization)
./build/g4 <script.mac>     # Batch mode (headless simulation)
```

## Architecture

- Standard Geant4 application: `g4.cc` is the main entry point.
- User action classes in `include/` (`.hh` headers) and `src/` (`.cc` sources).
- `DetectorConstruction` builds detector geometry and material information.
- `PhysicsList` registers physics processes for simulation.
- `PrimaryGeneratorAction` configures the particle gun (type, energy, position).
- `RunAction`, `EventAction`, `StackingAction`, `SteppingAction` customize the
  simulation at different levels.
- `RunAction` is instantiated once in `g4.cc` and shared with `EventAction` and
  `SteppingAction` via constructor injection. It doubles as a shared state
  object for cross-action communication (event counting, aggregated data).
- `PhysicsList` uses `G4EmStandardPhysics_option4` as the default EM
  constructor; extend with `RegisterPhysics()` for hadronic, optical, etc.
- New files are picked up via `file(GLOB)` in `CMakeLists.txt`;
  adding a source file requires re-running `cmake -B build .` to re-glob.

## Agent SKILLs

- Use `geant4-planer` to plan, analyze and build 

## Conventions

- C++17 (set in `CMakeLists.txt`).
- Use snake case for variable names.
- Prefix Geant4 object variables by type:
  `mat_` (material), `solid_` (solid), `logic_` (logical volume),
  `phys_` (physical volume), `elem_` (element), `iso_` (isotope),
  `mpt_` (material properties table).
- Header extension is `.hh`, source extension is `.cc` (not `.hpp` / `.cpp`).
- Include guard style is bare `#ifndef FOO` / `#define FOO` (no `_H` suffix).
- Include user headers with `"header"` quotes;
  Include system and library headers with `<header>` quotes.
- Random seed is set from `time(NULL)` by default;
  consider making it a CLI argument for reproducibility.
