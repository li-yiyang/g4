---
name: geant4-detector-construction
description: Geant4 detector construction — materials, geometry, EM fields, optical surfaces. Plan-first interactive workflow: research and ask clarifying questions before any implementation.
---

# Geant4 Detector Construction

Build `DetectorConstruction::Construct()`. Covers materials, geometry,
optical surfaces, and electromagnetic fields.

**Plan first, build after confirmed.** When the user gives an abstract
detector description, do NOT jump to code. Research the target, propose
design options, ask clarifying questions, and store knowledge under
`project/knowledge/`. Only proceed to code after the user confirms the
full design plan.

**Never make up values.** Always research known parameters (energy ranges,
common materials, typical dimensions) or ask the user for exact numbers.

---

## Style Guide

All generated code must follow these conventions.

### Naming

- **`snake_case`** for all variable names.
- **NIST Manager** named as `nist_mana`
- **Prefix by type:**

  |Prefix     |Type                       |Example                      |
  |-----------|---------------------------|-----------------------------|
  |`iso_`     |`G4Isotope`                |`iso_u235`                   |
  |`elem_`    |`G4Element`                |`elem_h`, `elem_b_enriched`  |
  |`mat_`     |`G4Material`               |`mat_water`, `mat_air`       |
  |`solid_`   |`G4VSolid`                 |`solid_world`, `solid_target`|
  |`logic_`   |`G4LogicalVolume`          |`logic_world`, `logic_target`|
  |`phys_`    |`G4VPhysicalVolume`        |`phys_world`, `phys_target`  |
  |`mpt_`     |`G4MaterialPropertiesTable`|`mpt_water`                  |

- **Suffix for derived quantities:** `vacuum_density`, `target_radius`, `field_strength`.

### Inline Literals

Use literal values directly in constructors — do **not** extract into
intermediate variables if the value appears only once. This improves
readability.

```cpp
// DO:
auto* elem_h = new G4Element("Hydrogen", "H", 1., 1.01 * g / mole);

// DON'T:
G4double hydrogen_molar_mass = 1.01 * g / mole;
auto* elem_h = new G4Element("Hydrogen", "H", 1., hydrogen_molar_mass);
```

Extract a variable only when the same value is reused in multiple places.

---

## Interactive Workflow

Two phases: **Planning** (Phase 0) then **Implementation** (Steps 1–5).
Do NOT skip Phase 0. Do NOT write code until Phase 0 is confirmed.

### Phase 0 — Planning & Research

When the user provides an abstract description (e.g., "a scintillator
detector for muons at sea level"), do NOT implement. Instead, research
and ask questions.

#### 0a — Target Research

Identify what the detector is meant to detect. Research:

1. **Target particle** — type, common energy range at the given environment.
2. **Flux / rate** — typical particle flux at the given location/condition.
3. **Background signals** — what other particles are present? what levels?
4. **Interaction mechanisms** — how does the target interact with candidate
   detector materials? (energy loss, cross sections, range)

Store findings in `knowledge/target-info.md` relative to project root:

```markdown
# Target: {{target_particle}} at {{environment}}

- **Typical energy range:** {{energy_min}} – {{energy_max}} {{unit}}
- **Typical flux:** {{flux}} (source: {{reference}})
- **Background:** {{background_particles}} at {{background_level}}
- **Key interaction:** {{interaction_mechanism}} in {{candidate_material}}
```

**Do not make up energy ranges or fluxes.** Search known references
(PDG, NIST, published papers, Geant4 examples) for realistic numbers.

#### 0b — Geometry Design Research

Research common detector design patterns for the target. Present options:

1. **Shape** — common geometries (slab, cylinder, sphere, segmented, array).
2. **Typical dimensions** — what sizes are used in real detectors for this
   target? Give ranges from literature.
3. **Placement** — where should the detector sit relative to the source or
   environment?
4. **World / environment** — what surrounds the detector? air, vacuum, soil,
   water, shielding?

Store findings in `knowledge/geometry-design-plans.md` relative to project root:

```markdown
# Geometry Design Plans: {{detector_name}}

## Option A: {{design_name_a}}
- Shape: {{shape}}, dimensions: {{dims}}
- Pros: {{pros}}
- Cons: {{cons}}

## Option B: {{design_name_b}}
- Shape: {{shape}}, dimensions: {{dims}}
- Pros: {{pros}}
- Cons: {{cons}}

## Recommended: {{recommendation}}
```

**Ask the user** to choose a design or provide exact dimensions. If the
user does not know, recommend based on research and explain why.

#### 0c — Material Research

Research common detector materials for the target:

1. **Active material** — scintillator type (plastic, liquid, crystal,
   gas), semiconductor, or other. List pros/cons per option.
2. **Key properties** — density, light yield, decay time, radiation
   length, refractive index, emission spectrum.
3. **Structural materials** — housing, support, wrapping, optical coupling.
4. **Available NIST names** — check `references/material-names.md` for
   pre-built Geant4 materials.

Store findings in `knowledge/materials.md` relative to project root:

```markdown
# Materials: {{detector_name}}

## Active Material Options
| Material | Density (g/cm³) | Light Yield (ph/MeV) | Decay Time (ns) | NIST Name |
|----------|----------------|---------------------|-----------------|-----------|
| {{mat1}} | {{d1}}         | {{ly1}}             | {{dt1}}         | {{nist1}} |
| {{mat2}} | {{d2}}         | {{ly2}}             | {{dt2}}         | {{nist2}} |

## Recommended: {{recommended_material}} — because {{reason}}
```

**Ask the user** to choose materials. If the user does not know, recommend
the best option and explain why.

#### 0d — Sensitive Detector & Readout

Ask:

1. **What is the sensitive detector?** A specific volume, or the whole
   active volume? What type of SD (scintillation, tracker, calorimeter)?
2. **What should be recorded?** Energy deposit, hit position, hit time,
   number of optical photons, track ID, particle type?
3. **Threshold / cuts?** Energy threshold for recording a hit?

#### 0e — Design Validation

Before proceeding to implementation, validate the design with empirical
estimates:

1. **Signal strength** — given the target flux, detector size, and
   interaction probability, how many signal events per second/hour?
   Is this sufficient for the user's goal?
2. **Energy deposit** — using the Bethe-Bloch formula (or range tables),
   estimate typical energy deposit in the active volume. Does it exceed
   the detection threshold?
3. **Background rejection** — can the design distinguish signal from
   background? (timing, energy window, coincidence, shielding)

Store findings in `knowledge/sd-design.md` relative to project root:

```markdown
# Design Validation

- **Expected signal rate:** {{rate}} events/{{time}}
- **Typical energy deposit:** {{edep}} {{unit}} (threshold: {{threshold}})
- **S/N ratio:** {{snr}} (background: {{bg_rate}} events/{{time}})
- **Verdict:** {{pass_or_adjust}} — {{explanation}}
```

If the signal is too weak or the design is impractical, propose adjustments
and re-validate.

#### 0f — Multi-Turn Dialogue & Confirmation

**Continue asking questions until all aspects are confirmed.** Use multiple
turns. Never proceed with partial information. The user must explicitly
confirm:

- [ ] Target particle and energy range
- [ ] Geometry shape and exact dimensions
- [ ] Material choice for all volumes
- [ ] Sensitive detector type and readout
- [ ] World / environment setup
- [ ] Design validation passes

Only when **all items are confirmed**, proceed to Step 1.

**Gate:** User confirms the full design plan. Do NOT write code before this gate.

---

### Step 1 — Materials

Reference: `references/geant4-materials.md` (API) · `references/material-names.md` (NIST catalog)

Ask:

1. **What materials does the detector need?** List all. Look up available NIST names in `references/material-names.md`.
2. **For each material: NIST pre-built, custom mixture, or NIST with modifications?**
   - NIST: use `G4NistManager::Instance()->FindOrBuildMaterial("G4_XXX")`.
   - Custom: ask for density, elements/isotopes, fractions (atom count or mass).
   - Modified NIST: ask for base name, dopant element, dopant fraction.
3. **Any optical properties?** If yes, note for Step 4.

### Step 2 — Geometry

Reference: `references/geant4-geometry.md`

#### 2a — Solids

1. **What is the world volume?** Usually a box with air/vacuum.
2. **List all detector components.** For each: shape type and all dimensions.
   See `references/geant4-geometry.md` for the parameter table of each CSG solid.
3. **Boolean solids?** Which two solids, operation, and second-solid transform.
4. **Repeated structures?** Use `G4PVReplica` / `G4PVDivision` / `G4PVParameterised`.
   Ask for count, axis, width, offset.

#### 2b — Logical Volumes

For each solid: bind material, set vis colour, optionally attach sensitive
detector or user limits.

```cpp
auto* logic_target = new G4LogicalVolume(solid_target, mat_lead, "Target");
logic_target->SetVisAttributes(G4VisAttributes(G4Colour::Red()));
```

Ask: colour per volume? sensitive detector? user limits?

#### 2c — Physical Volumes

For each logical volume, ask: **mother**, **position** (G4ThreeVector),
**rotation** (nullptr if none), **copy number**.

```cpp
new G4PVPlacement(nullptr, G4ThreeVector(0, 0, offset),
                  logic_child, "Child", logic_mother, false, 0, true);
```

Replicas/divisions — ask count, axis, width, offset.

### Step 3 — Electromagnetic Field (optional)

Reference: `references/geant4-em-field.md` (API) · `references/magnetic-transportation.md` (looper control)

Ask:

1. **Is a field needed?** Skip if no.
2. **Type?** Uniform B, uniform E, combined, custom, gravity.
3. **Field vector** — components and units.
4. **Global or local?** Local → ask which logical volume.
5. **Accuracy?** Use defaults (`DeltaOneStep=0.25mm`, `DeltaIntersection=0.001mm`,
   `EpsilonMin=1e-5`, `EpsilonMax=1e-4`) unless user specifies otherwise.
6. **Looper killing thresholds?** See `references/magnetic-transportation.md`. For low-energy
   applications, recommend low thresholds (warning 1 keV, important 1 MeV).

Primary pattern (G4FieldBuilder, Geant4 11.3+):

```cpp
#include <G4FieldBuilder.hh>
auto* mag_field = new G4UniformMagField(G4ThreeVector(0., 0., 1.5 * tesla));
G4FieldBuilder::Instance()->SetGlobalField(mag_field);
G4FieldBuilder::Instance()->ConstructFieldSetup();
```

For the legacy API, see `references/geant4-em-field.md`.

### Step 4 — Optical Processes (optional)

Reference: `references/geant4-optical.md`

Ask:

1. **Optical photons?** Skip if no.
2. **Which materials need optical properties?** For each:
   - Refractive index (energy/wavelength range + values)
   - Absorption length (or use large value if transparent)
   - Scintillation: yield, fast/slow time constants, yield ratio, emission spectrum
   - Cherenkov: refractive index only
3. **Which boundaries need optical surfaces?** For each:
   - Type: `dielectric_metal` or `dielectric_dielectric`
   - Model: `unified` (recommended) or `glisur`
   - Finish: `polished`, `ground`, etc.
   - Reflectivity, transmittance, efficiency values
   - Border surface or skin surface?

### Step 5 — Sensitive Detectors & Hits

Reference: `references/sd-hit.md` (API) · `references/sd-recipes.md` (patterns)

The sensitive detector extracts data from steps in sensitive volumes
and stores it as hits. This is the bridge between geometry and data output.

#### 5a — Choose a Pattern

Based on detector type, select the appropriate pattern from
`references/sd-recipes.md`:

| Detector Type | Pattern | Example |
|--------------|---------|---------|
| Simple counter (total edep only) | A: SteppingAction | B4a |
| Segmented calorimeter | B: Pre-allocated accumulated hits | B4c |
| Tracker / wire chamber | C: Per-step created hits | B2a/B2b |
| Scintillator / hodoscope | D: One-hit-per-element | B5 Hodoscope |
| Dose / flux scoring | E: G4MultiFunctionalDetector | B3a/B3b |
| Multi-subsystem experiment | F: Multiple SD types | B5 |

Load `references/sd-recipes.md` for full code patterns per pattern.

#### 5b — Ask the User

1. **Which volumes are sensitive?** List all logical volumes that
   should record hits.
2. **What data should each hit store?** Common choices:
   - Energy deposit (`step->GetTotalEnergyDeposit()`)
   - Hit position (global or local)
   - Hit time (`step->GetPreStepPoint()->GetGlobalTime()`)
   - Track ID, particle type, PDG charge
   - Volume copy number (for segmented detectors)
3. **One hit per step or accumulated per cell?** This determines
   whether to use Pattern B vs. Pattern C/D.
4. **Custom G4VHit subclass needed?** What data members?
5. **Use G4MultiFunctionalDetector instead?** (Pattern E — no custom
   code needed for simple scoring.)

#### 5c — Generate the Code

For Patterns B/C/D/F (custom SD + Hit), create:

1. **Hit header** (`include/MyHit.hh`) — `G4VHit` subclass with
   data members, allocator boilerplate, getters/setters.
2. **Hit source** (`src/MyHit.cc`) — allocator definition,
   `Print()` implementation.
3. **SD header** (`include/MySD.hh`) — `G4VSensitiveDetector`
   subclass.
4. **SD source** (`src/MySD.cc`) — `Initialize()`, `ProcessHits()`.
5. **DetectorConstruction** — `ConstructSDandField()` method.

For Pattern A (SteppingAction), no SD/Hit classes are needed. Just
accumulate data directly in `SteppingAction::UserSteppingAction()`.

For Pattern E (MultiFunctionalDetector), register primitives in
`ConstructSDandField()`. No custom Hit/SD classes.

See `references/sd-hit.md` for the complete API reference, including
G4Allocator boilerplate, G4THitsCollection usage, and G4SDManager
collection ID retrieval patterns.

**Gate:** User confirms SD pattern, hit data, and which volumes are sensitive.

---

## Code Generation Order

**Only after Phase 0 is confirmed and Steps 1–5 answers are gathered.**
Generate in this order:

```
DetectorConstruction::Construct():
  Materials → Solids → Logical Volumes → Physical Volumes
    → Optical Surfaces → Field Setup → Return phys_world

DetectorConstruction::ConstructSDandField():
  SD Registration → Hit Collection Setup → Attach to Logical Volumes

Separate files (per Step 5):
  MyHit.hh / MyHit.cc → MySD.hh / MySD.cc
```

- World volume material: outermost (`G4_Galactic` or `G4_AIR`).
- Use **exact values** confirmed by the user — do not invent numbers.
- See individual reference files for detailed constructor signatures and
  code patterns.

---

## Knowledge Directory

Research findings from Phase 0 are stored under `project/knowledge/`:

| File | Content |
|------|---------|
| `project/knowledge/target-info.md` | Target particle, energy range, flux, background, interaction mechanism |
| `project/knowledge/geometry-design-plans.md` | Design options with pros/cons, recommended geometry |
| `project/knowledge/materials.md` | Candidate materials with properties, NIST names, recommendation |
