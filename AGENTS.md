# AGENTS.md

## Environment Setup

```bash
source $GEANT4_PREFIX/bin/geant4.sh
cmake -B build .

# For LSP support
ln -s "$(pwd)/build/compile_commands.json" "$(pwd)/compile_commands.json"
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

## Gitignore gotcha

`.gitignore` uses `.*` (ignore all dotfiles/dotdirs). Only `.gitignore` and
`.agents` are explicitly un-ignored. Any new dot-directory or dot-file you
create (`.vscode/`, `.env`, etc.) will be silently ignored by git unless you
add a `!` exception.

## Architecture

- `g4.cc` is the main entry point.
- User action classes in `include/` (`.hh` headers) and `src/` (`.cc` sources).
- `RunAction` is instantiated once in `g4.cc` and shared with `EventAction` and
  `SteppingAction` via constructor injection. It doubles as shared state for
  cross-action communication (event counting, aggregated data).
- `PhysicsList` uses `G4EmStandardPhysics_option4` as default EM constructor.
- New source files picked up via `file(GLOB)` in `CMakeLists.txt` — adding a
  source file requires re-running `cmake -B build .` to re-glob.
- No tests, no CI, no lint/formatter configuration exists in this repo.

## Skills

OpenCode skills live under `.agents/skills/`. When you create a new skill,
place it there. Available skills: `geant4-analyzer`, `geant4-choose-physics-list`,
`geant4-data-dump`, `geant4-detector-construction`, `geant4-particles`,
`geant4-planer`, `geant4-visualization`, `plot-style`, `skill-creator`.

## Conventions

- C++17 (`CMakeLists.txt`).
- Snake case for variables.
- Prefix Geant4 object variables by type:
  `mat_` (material), `solid_` (solid), `logic_` (logical volume),
  `phys_` (physical volume), `elem_` (element), `iso_` (isotope),
  `mpt_` (material properties table).
- Member variables prefixed with `f` (e.g. `fRunAction`).
- Header extension `.hh`, source extension `.cc`.
- Include guards: bare `#ifndef FOO` / `#define FOO` (no `_H` suffix).
- User headers with `"quotes"`, system/library headers with `<angle>`.
- Random seed from `time(NULL)` — consider making it a CLI argument for
  reproducibility.
