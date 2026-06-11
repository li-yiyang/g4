---
name: geant4-planer
description: >
  Load when the user wants to plan, create, analyze, or update a Geant4 simulation
  project.
---

# Geant4 Project Planner

**Ask questions at each phase; get user confirmation before proceeding.** Interview user relentlessly about every aspect of this plan until we reach a shared understanding. Walk down each branch of the design tree, resolving dependencies between decisions one-by-one. For each question, provide your recommended answer(s).

Ask the questions one at a time.

## Project Status Tracking

Maintain a `TODO.md` at project root with phase status table and completion reports. Update after each confirmed phase.

For existing projects without `TODO.md`: scan source tree, estimate current phase, generate initial TODO.md, and ask the user to confirm the assessment.

## Workflow

### Phase 1: Geometry & Materials

- Ask about detector shape, dimensions, sub-volumes, materials.
- **Required**: ask whether parameterised volumes are needed (repeated structures).
- Delegate to `geant4-detector-construction` skill for code generation.
- Generate report of updated geometry and materials after modification.
- Run GUI visualization — interview user relentlessly whether the Geometry and Materials is correct. user must visually confirm geometry before proceeding.

### Phase 2: Physics List (only after Phase 1)

- Ask about particles of interest, energy range, and relevant physical processes.
- Delegate to `geant4-choose-physics-list` skill.
- Apply optimization: production cuts, boundary conditions, step limits, energy thresholds.
- First run must complete without errors before fine-tuning.

### Phase 3: Primary Particle Source

- Extract geometry info from Phase 1 to determine valid source positions.
- Ask about particle type, source position, energy distribution, angular distribution.
- Use `G4GeneralParticleSource` (GPS) for simple distributions, custom `G4VUserPrimaryGeneratorAction` for complex ones.
- If particle source breaks the Physics List in Phase 2, redo Phase 2.
- Optionally run visualization with trajectories to verify.

### Phase 4: Scoring & Output

- Interview user relentlessly what physical quantities to record (energy deposit, hit positions, times, particle type), what format of data to output until we reach a shared understanding.
- Delegate to `geant4-data-dump` skill for output format and implementation.
- Apply data minimization: store only essential variables, use compact types.
- Generate report of output data format.

### Phase 5: Analysis & Reconstruction

- Interview user relentlessly about analysis steps: calibration, clustering, reconstruction, background subtraction until we reach a shared understanding.
- Choose tooling: ROOT macros, Python (uproot/awkward/numpy/matplotlib), or Geant4 built-in.
- Generate a skeleton analysis script. Delegate detailed analysis to `geant4-analyzer` skill.
- Check if the final result is physically correct, redo previous Phases if not. 

## Integration with Sub-Skills

|Skill                         |Phase                             |
|------------------------------|----------------------------------|
|`geant4-detector-construction`|1 — geometry and materials        |
|`geant4-visualization`        |1 — GUI verification; final report|
|`geant4-choose-physics-list`  |2 — physics list configuration    |
|`geant4-particles`            |3 - particles infomations         |
|`geant4-data-dump`            |4 — data output                   |
|`geant4-analyzer`             |5 — analysis                      |

## Final Output

After all phases: complete source files, build/run instructions, skeleton analysis script, and up-to-date `TODO.md`.
