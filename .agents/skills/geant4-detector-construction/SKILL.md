---
name: geant4-detector-construction
description: >
  Load when the user wants to build or modify Geant4 detector geometry, define
  materials, set up EM fields, configure optical surfaces, or create sensitive
  detectors. Plan-first workflow: research and ask clarifying questions before
  implementation.
---

# Geant4 Detector Construction

Build `DetectorConstruction::Construct()`. Covers materials, geometry, optical surfaces, EM fields, and sensitive detectors.

**Plan first, build after confirmed.** Research the target, propose options, ask questions, store knowledge under `project/knowledge/`. Only write code after confirmation. **Never make up values** — research or ask.

## Interactive Workflow

Two phases: Planning (Phase 0) then Implementation (Steps 1–5). Do not skip Phase 0.

### Phase 0 — Planning & Research

#### 0a — Target Research

Identify what the detector detects. Research: target particle type and energy range, typical flux, background signals, interaction mechanisms with candidate materials. Store in `project/knowledge/target-info.md`.

#### 0b — Geometry Design

Research common detector patterns. Present options with shape, dimensions, placement, world/environment. Store in `project/knowledge/geometry-design-plans.md`.

#### 0c — Material Research

Research active materials (scintillator, semiconductor, etc.) with properties (density, light yield, decay time, radiation length, refractive index). Check `references/material-names.md` for available NIST names. Store in `project/knowledge/materials.md`.

#### 0d — Sensitive Detector & Readout

Ask: which volumes are sensitive? What to record (energy, position, time, photons, track ID)? Threshold?

#### 0e — Design Validation

Estimate signal rate, typical energy deposit (Bethe-Bloch), S/N ratio. If signal is too weak, propose adjustments.

#### 0f — Confirmation

Continue asking until all confirmed: target/energy, geometry/dimensions, materials, SD type, world setup, validation passes. Only then proceed to Step 1.

**Gate:** Full design plan confirmed. Do not write code before this gate.

---

### Step 1 — Materials

Reference: `references/geant4-materials.md` (API), `references/material-names.md` (NIST catalog)

List all materials needed. For each: NIST pre-built (`G4NistManager::FindOrBuildMaterial("G4_XXX")`), custom mixture (density, elements, fractions), or NIST with modifications. Note any optical properties for Step 4.

### Step 2 — Geometry

Reference: `references/geant4-geometry.md`

**Solids:** World volume + detector components. For each: shape type and dimensions. Boolean solids? Repeated structures (Replica/Division/Parameterised)?

**Logical Volumes:** Bind material, set vis colour, optionally attach SD or user limits.

**Physical Volumes:** Mother, position, rotation, copy number.

### Step 3 — EM Field (optional)

Reference: `references/geant4-em-field.md`, `references/magnetic-transportation.md`

Ask: field needed? type (uniform B/E, combined, gravity)? vector? global/local? Use G4FieldBuilder (Geant4 11.3+):

```cpp
#include <G4FieldBuilder.hh>
auto* field = new G4UniformMagField(G4ThreeVector(0., 0., 1.5 * tesla));
G4FieldBuilder::Instance()->SetGlobalField(field);
G4FieldBuilder::Instance()->ConstructFieldSetup();
```

### Step 4 — Optical Processes (optional)

Reference: `references/geant4-optical.md`

Ask: which materials need optical properties? (refractive index, absorption, scintillation yield/spectrum, Cherenkov). Which boundaries need optical surfaces? (type, model, finish, reflectivity). Border or skin surface?

### Step 5 — Sensitive Detectors & Hits

Reference: `references/sd-hit.md` (API), `references/sd-recipes.md` (patterns)

| Detector Type | Pattern |
|--------------|---------|
| Simple counter (total edep) | A: SteppingAction |
| Segmented calorimeter | B: Pre-allocated accumulated hits |
| Tracker / wire chamber | C: Per-step created hits |
| Scintillator / hodoscope | D: One-hit-per-element |
| Dose / flux scoring | E: G4MultiFunctionalDetector |
| Multi-subsystem | F: Multiple SD types |

Ask: which volumes are sensitive? what data per hit (edep, position, time, track ID, PDG, copy number)? one hit per step or accumulated per cell? custom G4VHit subclass needed?

Generate code: Hit header/source (`include/MyHit.hh`, `src/MyHit.cc`), SD header/source (`include/MySD.hh`, `src/MySD.cc`), `DetectorConstruction::ConstructSDandField()`.

## Code Generation Order

Only after Phase 0 confirmed and Steps 1–5 answers gathered:

```
Construct():
  Materials → Solids → Logical Volumes → Physical Volumes
    → Optical Surfaces → Field Setup → Return phys_world

ConstructSDandField():
  SD Registration → Hit Collection Setup → Attach to Logical Volumes

Separate files:
  MyHit.hh / MyHit.cc → MySD.hh / MySD.cc
```

## Knowledge Directory

| File | Content |
|------|---------|
| `project/knowledge/target-info.md` | Target particle, energy range, flux, background |
| `project/knowledge/geometry-design-plans.md` | Design options, recommended geometry |
| `project/knowledge/materials.md` | Candidate materials, properties, NIST names |
