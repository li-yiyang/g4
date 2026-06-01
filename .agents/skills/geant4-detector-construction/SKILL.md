---
name: geant4-detector-construction
description: Geant4 detector construction — materials, geometry, EM fields, optical surfaces. Interactive question-driven workflow.
---

# Geant4 Detector Construction

Build `DetectorConstruction::Construct()`. Covers materials, geometry,
optical surfaces, and electromagnetic fields.

**When loaded, ask the user questions to gather concrete values before writing
code.** Never assume dimensions, materials, hierarchy, field parameters, or
optical properties.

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

Follow steps 1–4 in order. For each step, ask questions, then produce code.
Full API details and code patterns are in the reference files — point the user
there for in-depth documentation.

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

---

## Code Generation Order

After gathering all answers, generate `Construct()` in this order:

```
Materials → Solids → Logical Volumes → Physical Volumes
  → Optical Surfaces → Field Setup → Return phys_world
```

- World volume material: outermost (`G4_Galactic` or `G4_AIR`).
- Use **exact values** confirmed by the user — do not invent numbers.
- See individual reference files for detailed constructor signatures and
  code patterns.
