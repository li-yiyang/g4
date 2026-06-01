# Geant4 Optical Processes — API Reference

See also: <https://geant4-userdoc.web.cern.ch/UsersGuides/ForApplicationDeveloper/html/TrackingAndPhysics/physicsProcess.html#optical-photon-processes>

---

## Overview

Optical photon processes: Cherenkov, scintillation, absorption, Rayleigh
scattering, wavelength shifting (WLS), Mie scattering, and boundary
interactions. Register via `G4OpticalPhysics` (or individually). Materials
and surfaces must carry `G4MaterialPropertiesTable`.

---

## G4MaterialPropertiesTable

### Vector Properties (energy/wavelength-dependent)

```cpp
#include <G4MaterialPropertiesTable.hh>

auto* mpt_scint = new G4MaterialPropertiesTable();

std::vector<G4double> energy = {1.0 * eV, 2.0 * eV, 3.0 * eV, 4.0 * eV, 5.0 * eV};

std::vector<G4double> rindex = {1.5, 1.5, 1.5, 1.5, 1.5};
mpt_scint->AddProperty("RINDEX", energy.data(), rindex.data(), energy.size());

std::vector<G4double> abs_len = {10. * m, 10. * m, 5. * m, 1. * m, 0.1 * m};
mpt_scint->AddProperty("ABSLENGTH", energy.data(), abs_len.data(), energy.size());
```

### Constant Properties (scalar)

```cpp
mpt_scint->AddConstProperty("SCINTILLATIONYIELD", 10000. / MeV);
mpt_scint->AddConstProperty("RESOLUTIONSCALE",    1.0);
mpt_scint->AddConstProperty("FASTTIMECONSTANT",   2.1 * ns);
mpt_scint->AddConstProperty("SLOWTIMECONSTANT",   10. * ns);
mpt_scint->AddConstProperty("YIELDRATIO",         0.8);
```

### Attach to Material

```cpp
mat_scint->SetMaterialPropertiesTable(mpt_scint);
```

### Property Names Reference

| Property | V/C | Description |
|----------|:---:|-------------|
| `RINDEX` | V | Refractive index |
| `ABSLENGTH` | V | Absorption length [length] |
| `RAYLEIGH` | V | Rayleigh scattering length [length] |
| `MIEHG` | V | Mie scattering forward/backward asymmetry |
| `SCINTILLATIONYIELD` | C | Photons per MeV |
| `RESOLUTIONSCALE` | C | Gaussian smearing width of yield |
| `FASTTIMECONSTANT` | C | Fast scintillation decay time |
| `SLOWTIMECONSTANT` | C | Slow scintillation decay time |
| `YIELDRATIO` | C | Ratio fast/total scintillation yield |
| `FASTCOMPONENT` | V | Emission spectrum — fast component |
| `SLOWCOMPONENT` | V | Emission spectrum — slow component |
| `WLSABSLENGTH` | V | WLS absorption length |
| `WLSCOMPONENT` | V | WLS emission spectrum |
| `WLSTIMECONSTANT` | C | WLS decay time |

V=Vector (energy-dependent), C=Const (scalar)

---

## G4OpticalSurface

### Construction

```cpp
#include <G4OpticalSurface.hh>

auto* surf_pmt = new G4OpticalSurface("PMTSurface");

// Type
surf_pmt->SetType(dielectric_metal);       // reflective (mirror, PMT)
surf_pmt->SetType(dielectric_dielectric);  // refractive (scintillator ↔ glass)

// Model
surf_pmt->SetModel(unified);  // recommended
surf_pmt->SetModel(glisur);   // legacy GEANT 3.21

// Finish
surf_pmt->SetFinish(polished);
surf_pmt->SetFinish(ground);
surf_pmt->SetFinish(polishedfrontpainted);
surf_pmt->SetFinish(polishedbackpainted);
surf_pmt->SetFinish(groundfrontpainted);
surf_pmt->SetFinish(groundbackpainted);
```

### Surface Properties Table

```cpp
auto* mpt_surf = new G4MaterialPropertiesTable();

std::vector<G4double> energy = {1.0 * eV, 4.0 * eV};
std::vector<G4double> refl   = {0.9, 0.9};
std::vector<G4double> eff    = {0.3, 0.3};

mpt_surf->AddProperty("REFLECTIVITY",  energy.data(), refl.data(), 2);
mpt_surf->AddProperty("EFFICIENCY",    energy.data(), eff.data(),  2);

// Unified model parameters (optional)
mpt_surf->AddConstProperty("SPECULARLOBECONSTANT",  0.3);
mpt_surf->AddConstProperty("SPECULARSPIKECONSTANT", 0.2);
mpt_surf->AddConstProperty("BACKSCATTERCONSTANT",   0.1);

surf_pmt->SetMaterialPropertiesTable(mpt_surf);
```

### Surface Property Names

| Property | V/C | Description |
|----------|:---:|-------------|
| `REFLECTIVITY` | V | Reflection probability (0–1) |
| `TRANSMITTANCE` | V | Transmission probability (0–1) |
| `EFFICIENCY` | V | Detection efficiency (0–1) |
| `SPECULARLOBECONSTANT` | C | Specular lobe (unified model) |
| `SPECULARSPIKECONSTANT` | C | Specular spike (unified model) |
| `BACKSCATTERCONSTANT` | C | Backscatter (unified model) |

---

## Logical Border Surface

Between two specific physical volumes:

```cpp
#include <G4LogicalBorderSurface.hh>

new G4LogicalBorderSurface("ScintToPMT",
    phys_scint,    // G4VPhysicalVolume* — side A
    phys_pmt,      // G4VPhysicalVolume* — side B
    surf_pmt);     // G4OpticalSurface*
```

## Logical Skin Surface

On all boundaries of a logical volume:

```cpp
#include <G4LogicalSkinSurface.hh>

new G4LogicalSkinSurface("ReflectorSkin",
    logic_reflector,  // G4LogicalVolume*
    surf_reflector);  // G4OpticalSurface*
```

---

## Optical Physics Registration

### Simple (G4OpticalPhysics)

```cpp
#include <G4OpticalPhysics.hh>

auto* optical_physics = new G4OpticalPhysics();
RegisterPhysics(optical_physics);
```

### Options

```cpp
optical_physics->SetMaxNumPhotonsPerStep(100);
optical_physics->SetMaxBetaChangePerStep(10.0);
optical_physics->SetTrackSecondariesFirst(kCerenkov, true);
optical_physics->SetTrackSecondariesFirst(kScintillation, true);
optical_physics->SetScintillationYieldFactor(1.0);
optical_physics->SetScintillationExcitationRatio(1.0);
optical_physics->SetFiniteRiseTime(true);
```

### Manual Registration

```cpp
RegisterPhysics(new G4Cerenkov());
RegisterPhysics(new G4Scintillation());
RegisterPhysics(new G4OpAbsorption());
RegisterPhysics(new G4OpRayleigh());
RegisterPhysics(new G4OpBoundaryProcess());
RegisterPhysics(new G4OpWLS());
RegisterPhysics(new G4OpMieHG());
```

---

## Common Patterns

### Scintillator + PMT

```cpp
// Scintillator material
auto* mpt_scint = new G4MaterialPropertiesTable();
std::vector<G4double> energy    = {1.0 * eV, 2.0 * eV, 3.0 * eV, 4.0 * eV};
std::vector<G4double> r_index   = {1.58, 1.58, 1.58, 1.58};
std::vector<G4double> abs_len   = {3. * m, 3. * m, 3. * m, 3. * m};
std::vector<G4double> emission  = {0.1, 1.0, 0.8, 0.3};

mpt_scint->AddProperty("RINDEX",    energy.data(), r_index.data(), 4);
mpt_scint->AddProperty("ABSLENGTH", energy.data(), abs_len.data(),  4);
mpt_scint->AddConstProperty("SCINTILLATIONYIELD", 10000. / MeV);
mpt_scint->AddConstProperty("RESOLUTIONSCALE",    1.0);
mpt_scint->AddConstProperty("FASTTIMECONSTANT",   2.1 * ns);
mpt_scint->AddConstProperty("YIELDRATIO",         1.0);
mpt_scint->AddProperty("FASTCOMPONENT", energy.data(), emission.data(), 4);
mat_scint->SetMaterialPropertiesTable(mpt_scint);

// PMT surface (dielectric_metal = detecting)
auto* surf_pmt = new G4OpticalSurface("PMTSurface");
surf_pmt->SetType(dielectric_metal);
surf_pmt->SetModel(unified);
surf_pmt->SetFinish(polished);

auto* mpt_pmt = new G4MaterialPropertiesTable();
std::vector<G4double> efficiency = {0.25, 0.30, 0.20, 0.05};
std::vector<G4double> refl_rest = {0.0, 0.0, 0.0, 0.0};
mpt_pmt->AddProperty("EFFICIENCY",   energy.data(), efficiency.data(), 4);
mpt_pmt->AddProperty("REFLECTIVITY", energy.data(), refl_rest.data(),  4);
surf_pmt->SetMaterialPropertiesTable(mpt_pmt);

new G4LogicalBorderSurface("ScintToPMT", phys_scint, phys_pmt, surf_pmt);
```

### Cherenkov Radiator

```cpp
auto* mpt_rad = new G4MaterialPropertiesTable();
std::vector<G4double> energy  = {1.5 * eV, 3.0 * eV, 4.5 * eV};
std::vector<G4double> r_index = {1.47, 1.47, 1.47};
std::vector<G4double> abs_len = {100. * m, 100. * m, 100. * m};

mpt_rad->AddProperty("RINDEX",    energy.data(), r_index.data(), 3);
mpt_rad->AddProperty("ABSLENGTH", energy.data(), abs_len.data(),  3);
mat_radiator->SetMaterialPropertiesTable(mpt_rad);
```
