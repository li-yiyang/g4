---
name: geant4-choose-physics-list
description: >
  Load when the user wants to choose or configure a Geant4 physics list, compare
  EM/hadronic constructors, set production cuts, or add optical physics.
---

# Geant4 Physics List Chooser

Pick the right physics configuration through interactive Q&A. Detailed reference tables and code patterns in `references/`. **Ask questions before recommending — never assume particles, energy range, or domain.**

## Interactive Workflow

Follow steps 0–6 in order.

### Step 0 — Load Target Information

If `project/knowledge/target-info.md` exists (from `geant4-detector-construction` Phase 0a), pre-populate answers for Steps 1–4.

### Step 1 — Domain & Particles

Ask: primary physics domain (HEP, medium-E nuclear/medical, low-E, shielding, nanoscale, optical), particles involved, kinetic-energy range.

### Step 2 — EM Physics

Recommend EM constructor based on domain. See `references/em-constructors.md` for full comparison of all 12 constructors.

| Domain | Recommended |
|--------|------------|
| Fast HEP scans | `G4EmStandardPhysics_option1` |
| General purpose | `G4EmStandardPhysics` |
| High precision | `G4EmStandardPhysics_option4` |
| Low-energy X-ray/gamma | `G4EmLivermorePhysics` |
| Medical | `G4EmPenelopePhysics` or option4 |
| Nanoscale (eV) | `G4EmDNAPhysics` |

### Step 3 — Hadronic Physics (optional)

If hadrons needed, recommend pre-built reference list or modular composition. See `references/hadronic-lists.md`.

| Domain | List |
|--------|------|
| General HEP | `FTFP_BERT` |
| HEP + accurate neutrons | `FTFP_BERT_HP` |
| Medium-E nuclear | `QGSP_BIC` |
| Shielding | `Shielding` |
| Neutrino beams | `NuBeam` |

### Step 4 — Special Processes

Ask about: optical photons (→ `G4OpticalPhysics`, see `references/optical.md`), radioactive decay, NeutronHP, step limiter.

### Step 5 — Production Cuts

| Cut | Use | Speed |
|-----|-----|-------|
| 1.0 mm | Large calorimeters | Fastest |
| 0.7 mm | Default | Balanced |
| 0.1 mm | High precision | Moderate |
| 0.01 mm | X-ray fluorescence | Slow |

### Step 6 — Verification

Before finalizing, critically examine:

**Background & Noise:** Are background particles covered by the physics list? If S/N analysis is needed, list MUST include background interactions.

**Physics Sufficiency:** Does list cover all target interactions across the full energy range? Check edge cases (sub-keV, super-GeV, near thresholds).

**Cuts & Performance:** Can cuts improve speed without hurting precision? Rule: range cut < (sensitive volume smallest dimension) / 10.

**Sub-Major Processes:** Fluorescence/Auger, MSC accuracy, bremsstrahlung biasing, polarization, decay chains, Birks quenching — are these relevant?

Produce verification table:

| Check | Status |
|-------|--------|
| Background particles covered? | yes/no |
| Physics sufficient for energy range? | yes/no |
| Cuts acceptable for precision? | yes/no |
| Performance optimizations applied? | yes/no |
| Sub-major processes considered? | yes/no |

If any check fails, revise before proceeding.

## Code Generation

Only after verification passes. Generate `PhysicsList` class (header + source) extending `G4VModularPhysicsList`. Code patterns in `references/patterns.md`.

## References

- `references/em-constructors.md` — Full EM constructor comparison
- `references/hadronic-lists.md` — Pre-built lists and builder components
- `references/patterns.md` — Code patterns (headers, sources, cuts)
- `references/examples.md` — Real-world configs from Geant4 11.4
- `references/optical.md` — G4OpticalPhysics setup and examples
