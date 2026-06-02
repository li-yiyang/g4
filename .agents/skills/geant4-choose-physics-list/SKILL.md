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

Follow steps 0–6 in order. Ask, confirm, generate code.

### Step 0 — Load Target Information

If `project/knowledge/target-info.md` exists (created by
`geant4-detector-construction` Phase 0a), read it to pre-populate
answers for Steps 1–4. This avoids redundant questions.

Extract from `target-info.md`:

| Field | Maps to |
|---|---|
| **Target particle** | Step 1 — which particles to simulate |
| **Typical energy range** | Step 1 — kinetic-energy range |
| **Background particles** | Step 6 — background/noise to account for |
| **Key interaction** | Steps 2–3 — which physics processes are critical |
| **Environment/conditions** | Step 4 — special processes (e.g., optical in water) |

If `target-info.md` does not exist, proceed to Step 1 and ask the
user directly.

**Gate:** Target particle and energy range identified (from file or user).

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

### Step 6 — Think Twice: Verification

**Before finalizing, critically examine the physics list.** Do not proceed
to code generation until all checks pass. Ask yourself:

#### 6a — Background & Noise

1. **What is the background/noise in this simulation?** If the target
   is, e.g., muons at sea level, the background includes gamma rays
   from natural radioactivity, electrons from cosmic-ray showers, and
   neutrons. Are these background particles relevant to the analysis?

2. **Does the physics list include processes for background particles?**
   If background particles interact with the detector, the physics list
   must register EM (and possibly hadronic) processes for them.
   Example: if neutrons are a background, `FTFP_BERT_HP` may be needed
   even if the primary particle is a gamma.

3. **If background is irrelevant**, note this explicitly. But if the
   user's analysis involves S/N ratio or background subtraction, the
   physics list MUST cover background interactions.

#### 6b — Physics List Sufficiency

1. **Is the current physics list enough to simulate correctly?** Review
   the target particle's interaction mechanisms from `target-info.md`.
   - Gamma: Compton scattering, photoelectric effect, pair production
     → EM constructor must cover the energy range.
   - Electrons/positrons: ionization, bremsstrahlung, multiple scattering
     → EM constructor must have a good MSC model.
   - Protons/ions: nuclear interactions, stopping power → need hadronic
     processes or ion physics.
   - Neutrons: elastic/inelastic scattering, capture → need `_HP` for
     <20 MeV or high-precision hadronic models.
   - Optical photons: Cherenkov, scintillation → need `G4OpticalPhysics`.

2. **Are there edge cases?** What happens at the lowest/highest energy?
   - Below 1 keV: EM standard models may be inaccurate; consider
     `G4EmLivermorePhysics` or `G4EmPenelopePhysics`.
   - Above 10 GeV: EM standard `option4` uses Goudsmit-Saunderson MSC;
     for extreme energies, verify MSC model validity.
   - Near production thresholds: secondaries may be suppressed if cuts
     are too high.

#### 6c — Cuts & Performance

1. **Can we add cuts/thresholds to improve performance?** Analyze the
   trade-off:
   - **Range cut (production threshold):** Default 0.7 mm. Raising to
     1 mm or higher speeds up simulation but suppresses low-energy
     secondaries. Is the detector sensitive to these?
   - **Energy cutoff in SteppingAction or EventAction:** Skip events
     below a threshold. Does the analysis need low-energy events?
   - **Track/step limits:** `G4UserLimits` per logical volume. Useful
     for large non-sensitive volumes.
   - **Physics list-level cuts:** Some EM constructors have internal
     thresholds (e.g., `G4EmStandardPhysics_option4` uses 100 eV
     lowest electron energy). Match these to the analysis needs.

2. **Do the current cuts affect precision?** If the range cut is
   higher than the detector's sensitive feature size, energy
   deposition may be misplaced. Rule of thumb:
   > range cut < (sensitive volume smallest dimension) / 10

#### 6d — Sub-Major Physics Processes

1. **Are there sub-major physics processes that might affect results?**
   Beyond the dominant interaction, consider:
   - **Fluorescence / Auger:** Important for low-energy X-ray
     detection: `G4EmLivermorePhysics` includes atomic de-excitation.
   - **Multiple scattering:** Affects spatial resolution.
     `option4` uses Goudsmit-Saunderson (most accurate);
     `option1` uses Urban (faster, less accurate at low E).
   - **Bremsstrahlung splitting / biasing:** For rare processes,
     variance reduction techniques may be needed.
   - **Polarization / spin effects:** If the simulation involves
     polarized beams, `G4EmLowEPPhysics` supports polarization.
   - **Radioactive decay chains:** If a source emits a decay chain
     (e.g., ²³²Th), `G4RadioactiveDecayPhysics` is needed even
     if the primary interest is only one gamma line.
   - **Optical photon yield saturation (Birks' law):** For
     scintillators with high dE/dx, Birks quenching may reduce
     light yield. Enabled via `G4OpticalParameters`.

#### 6e — Verification Summary

Produce a verification table:

| Check | Status | Note |
|-------|--------|------|
| Background particles covered? | {{yes/no}} | {{which processes cover them}} |
| Physics list sufficient for all energy range? | {{yes/no}} | {{low/high energy behavior}} |
| Cuts acceptable for precision? | {{yes/no}} | {{range cut vs. sensitive size}} |
| Performance optimizations applied? | {{yes/no}} | {{which cuts/thresholds}} |
| Sub-major processes considered? | {{yes/no}} | {{fluorescence/MSC/Birks/etc.}} |

**If any check fails**, revise the physics list selection (loop back to
the relevant step) before proceeding.

**Gate:** All verification checks pass.

---

## Code Generation

**Only after Step 6 verification passes.** Generate the `PhysicsList` class:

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

After Step 6 verification passes, present the final configuration:

- Print a summary: EM choice, hadronic choice, special processes, cut value.
- Show the **verification table** from Step 6e.
- Ask the user to confirm before writing code:
  > "Summary: EM = G4EmStandardPhysics_option4, no hadrons, cut = 0.7 mm.
  >  All 5 verification checks passed.
  >  Confirm (yes) or revise?"

If the user wants changes, loop back to the relevant step. If verification
failed earlier, explain what failed and propose a revision.

---

## References

For detailed information, consult the reference files:
- `references/em-constructors.md` — Full EM constructor comparison table
- `references/hadronic-lists.md` — Pre-built reference lists and builder components
- `references/patterns.md` — Complete code patterns with headers, sources, and cuts
- `references/examples.md` — Real-world PhysicsList configurations from Geant4 11.4 examples
- `references/optical.md` — G4OpticalPhysics setup, G4OpticalParameters, and 4 optical examples
