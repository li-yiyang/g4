---
name: geant4-planer
description: >
  Load when the user wants to plan, create, analyze, or update a Geant4 simulation
  project.
---

# Geant4 Project Planner

High-level planner/reviewer for Geant4 simulation projects. Coordinates specialized sub-skills through five sequential phases. **Ask questions at each phase; get user confirmation before proceeding.**

## Project Status Tracking

Maintain a `TODO.md` at project root with phase status table and completion reports. Update after each confirmed phase.

For existing projects without `TODO.md`: scan source tree, estimate current phase, generate initial TODO.md, and ask the user to confirm the assessment.

## Workflow

### Phase 1: Geometry & Materials

- Ask about detector shape, dimensions, sub-volumes, materials.
- **Required**: ask whether parameterised volumes are needed (repeated structures).
- Delegate to `geant4-detector-construction` skill for code generation.
- Run GUI visualization — user must visually confirm geometry before proceeding.

### Phase 2: Physics List

- Ask about particles of interest, energy range, and relevant physical processes.
- Delegate to `geant4-choose-physics-list` skill.
- Apply optimization: production cuts, boundary conditions, step limits, energy thresholds.
- First run must complete without errors before fine-tuning.

### Phase 3: Primary Particle Source

- Extract geometry info from Phase 1 to determine valid source positions.
- Ask about particle type, source position, energy distribution, angular distribution.
- Use `G4GeneralParticleSource` (GPS) for simple distributions, custom `G4VUserPrimaryGeneratorAction` for complex ones.
- Optionally run visualization with trajectories to verify.

### Phase 4: Scoring & Output

- Ask what physical quantities to record (energy deposit, hit positions, times, particle type).
- Apply data minimization: store only essential variables, use compact types.
- Delegate to `geant4-data-dump` skill for output format and implementation.

### Phase 5: Analysis & Reconstruction

- Ask about analysis steps: calibration, clustering, reconstruction, background subtraction.
- Choose tooling: ROOT macros, Python (uproot/awkward/numpy/matplotlib), or Geant4 built-in.
- Generate a skeleton analysis script. Delegate detailed analysis to `geant4-analyzer` skill.

## Integration with Sub-Skills

| Skill | Phase |
|-------|-------|
| `geant4-detector-construction` | 1 — geometry and materials |
| `geant4-visualization` | 1 — GUI verification; final report |
| `geant4-choose-physics-list` | 2 — physics list configuration |
| `geant4-data-dump` | 4 — data output |
| `geant4-analyzer` | 5 — analysis |

## Performance Tips

- Check geometry overlaps with `G4GeometryManager::VerifyOverlaps()`.
- Start with a reference physics list; only remove processes if certain they're irrelevant.
- Use `G4AnalysisManager` for ROOT output (thread-safe).
- Set higher production cuts in non-sensitive regions.
- Kill low-energy particles that cannot reach sensitive detectors.

## Final Output

After all phases: complete source files, build/run instructions, skeleton analysis script, and up-to-date `TODO.md`.
