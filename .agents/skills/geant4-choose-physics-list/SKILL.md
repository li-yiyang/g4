---
name: geant4-choose-physics-list
description: >
  Plans and chooses a Geant4 physics list through structured questions. Covers
  EM physics constructors, hadronic reference lists, modular list composition,
  optical/G4OpticalPhysics, G4OpticalParameters, and cut settings. Use when
  the user wants to "start a new project", "modify physics process of
  existing system", "balance performance and accuracy", or "compare
  differences between lists". Use ONLY for geant4 PhysicsList selection.
---

# Geant4 Physics List Chooser

Pick the right physics configuration for a Geant4 simulation through
interactive Q&A. Detailed reference tables, code patterns, and real-world
examples are in `references/`.

**When loaded, ask the user questions to gather concrete requirements before
recommending a configuration.** Never assume particles, energy range,
accuracy needs, or simulation domain.

---

## Style Guide

Generated code follows project conventions:

- **Class name:** `PhysicsList`, extends `G4VModularPhysicsList`
- **Header:** `.hh`, include guard bare `#ifndef PHYSICSLIST` / `#define PHYSICSLIST`
- **Modular style:** Register physics constructors via `RegisterPhysics()` in constructor
- **Verbosity:** `1` by default unless user specifies otherwise

See `references/patterns.md` for full header/source snippets.

---

## Interactive Workflow

Follow steps 1–5 in order. Ask, confirm, generate code.

### Step 1 — Domain & Particles

Ask:

1. **What is the primary physics domain?**
   - High-energy physics (GeV–TeV collider)
   - Medium-energy nuclear/medical (MeV–GeV)
   - Low-energy (<100 keV, X-rays, detector response)
   - Shielding / dosimetry (attenuation, neutron transport)
   - Nanoscale radiobiology (DNA damage)
   - Optical photon transport

2. **What particles are involved?** List all — e.g. gamma, e-/e+, muons,
   protons, neutrons, heavy ions, optical photons.

3. **What is the kinetic-energy range?** (e.g. 1 keV – 10 MeV, 100 MeV – 1 TeV)

### Step 2 — EM Physics

Based on the domain and energy range, recommend an EM constructor.
Show the user relevant options and ask them to confirm.

> **Reference:** `references/em-constructors.md` — full table with speed/accuracy,
> MSC models, RangeFactor, bins/decade, and special features for all 12 constructors.

Quick picks:
| Domain | Recommended EM Constructor |
|---|---|
| Fast HEP scans | `G4EmStandardPhysics_option1` |
| General purpose | `G4EmStandardPhysics` (default) |
| High precision | `G4EmStandardPhysics_option4` |
| Low-energy X-ray/gamma | `G4EmLivermorePhysics` |
| Medical physics | `G4EmPenelopePhysics` or option4 |
| Nanoscale (eV) | `G4EmDNAPhysics` |

### Step 3 — Hadronic Physics (optional)

If the user requires hadrons (protons, neutrons, pions, ions),
recommend a pre-built reference list or a custom modular composition.

Ask:
1. Which hadrons/ions are needed?
2. Typical kinetic-energy range?
3. Need HP neutrons (<20 MeV)? Need radioactive decay?

> **Reference:** `references/hadronic-lists.md` — full tables of pre-built
> reference lists and modular builder components.

Quick picks:
| Domain | Physics List |
|---|---|
| General HEP | `FTFP_BERT` |
| HEP + accurate neutrons | `FTFP_BERT_HP` |
| Medium-E nuclear (<10 GeV) | `QGSP_BIC` |
| Shielding / dosimetry | `Shielding` |
| Neutrino beams | `NuBeam` |
| Custom mix | See modular builders in hadronic-lists.md |

### Step 4 — Special Processes

Ask:
1. **Optical photons?** (Cherenkov, scintillation, WLS, boundary, absorption)
   → Add `G4OpticalPhysics`. Requires optical material properties and surfaces
   in `DetectorConstruction`. See `references/optical.md` for setup, parameters,
   and real-world examples from Geant4 (OpNovice, LXe, wls).

2. **Radioactive decay?** → Add `G4RadioactiveDecayPhysics`.
3. **NeutronHP?** → Use `_HP` variant or register `G4HadronElasticPhysicsHP`.
4. **Step limiter?** → `G4StepLimiterPhysics` or `G4UserLimits` on a logical volume.

### Step 5 — Production Cuts

Ask:
- **Default range cut:** Geant4 default is 0.7 mm. Smaller → more secondaries.

| Cut Value | Use | Speed |
|---|---|---|
| 1.0 mm | Large calorimeters | Fastest |
| 0.7 mm | Default, general purpose | Balanced |
| 0.1 mm | High precision | Moderate |
| 0.01 mm | X-ray fluorescence | Slow |

> **Reference:** `references/patterns.md` — code for `SetCuts()` with custom
> and per-particle cuts.

---

## Code Generation

After gathering all answers, generate the `PhysicsList` class:

1. **Header** (`include/PhysicsList.hh`): declare class inheriting `G4VModularPhysicsList`.
2. **Source** (`src/PhysicsList.cc`): includes, constructor with `RegisterPhysics()`,
   destructor, `SetCuts()` as confirmed.

> **Reference:** `references/patterns.md` — 6 code patterns including
> EM-only, reference list, modular EM+hadronic, EM+hadronic+optical,
> custom cuts, and PhysicsConstructor approach.

---

## Quick-Reference Decision Tree

```
EM only?
├─ Yes
│   ├─ HEP (GeV+), fast:    option1 / option2
│   ├─ General, balanced:   G4EmStandardPhysics (default)
│   ├─ High precision:      option3 / option4
│   ├─ Low-energy X-ray:    Livermore
│   ├─ Medical physics:     Penelope / option4
│   ├─ Polarized beams:     LowEP
│   ├─ Nanoscale (eV):      DNA
│   └─ + Optical?           → RegisterPhysics(new G4OpticalPhysics())
└─ No (needs hadrons)
    ├─ General HEP:              FTFP_BERT
    ├─ HEP + accurate neutrons:  FTFP_BERT_HP
    ├─ Medium-E nuclear:         QGSP_BIC / FTFP_BIC
    ├─ Shielding / dosimetry:    Shielding
    ├─ Neutrino beams:           NuBeam
    └─ Custom mix:               EM constructor + hadronic builders
```

---

## User Confirmation

After recommending a configuration:

- Print a summary: EM choice, hadronic choice, special processes, cut value.
- Ask the user to confirm before writing code:
  > "Summary: EM = G4EmStandardPhysics_option4, no hadrons, cut = 0.7 mm.
  >  Confirm (yes) or revise?"

If the user wants changes, loop back to the relevant step.

---

## References

For detailed information, consult the reference files:
- `references/em-constructors.md` — Full EM constructor comparison table
- `references/hadronic-lists.md` — Pre-built reference lists and builder components
- `references/patterns.md` — Complete code patterns with headers, sources, and cuts
- `references/examples.md` — Real-world PhysicsList configurations from Geant4 11.4 examples
- `references/optical.md` — G4OpticalPhysics setup, G4OpticalParameters, and 4 optical examples
