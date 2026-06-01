# Optical Physics

Geant4 optical photon physics is handled by `G4OpticalPhysics`, a physics
constructor that internally registers all optical processes. In Geant4 11.x,
there is no need to manually instantiate individual optical process classes
(`G4Cerenkov`, `G4Scintillation`, etc.). Configuration is done via the
singleton `G4OpticalParameters::Instance()`.

## Basic Setup

```cpp
#include <G4EmStandardPhysics_option4.hh>
#include <G4OpticalPhysics.hh>
#include <FTFP_BERT.hh>

// Start with a reference physics list
G4VModularPhysicsList* physicsList = new FTFP_BERT;

// Replace EM with high-precision option (recommended for optical)
physicsList->ReplacePhysics(new G4EmStandardPhysics_option4());

// Add optical physics — registers Cerenkov, Scintillation, Absorption,
// Rayleigh, Boundary, WLS automatically
auto opticalPhysics = new G4OpticalPhysics();
physicsList->RegisterPhysics(opticalPhysics);
```

## Processes Registered by G4OpticalPhysics

| Process | Class | Description |
|---|---|---|
| Cerenkov | `G4Cerenkov` | Cerenkov radiation from charged particles above threshold |
| Scintillation | `G4Scintillation` | Scintillation light in materials with SCINTILLATIONYIELD |
| Absorption | `G4OpAbsorption` | Absorption of optical photons in materials |
| Rayleigh scattering | `G4OpRayleigh` | Rayleigh scattering of optical photons |
| Boundary process | `G4OpBoundaryProcess` | Reflection/refraction at optical surfaces |
| WLS | `G4OpWLS` | Wavelength shifting (requires WLSABSLENGTH + WLSCOMPONENT) |
| Mie scattering | `G4OpMieHG` | Mie scattering (requires MIEHG property) |

All are automatically registered by `G4OpticalPhysics`. No individual process
headers or manual `RegisterProcess()` calls are needed.

## G4OpticalParameters Configuration

Key parameters accessible via `G4OpticalParameters::Instance()`:

```cpp
auto op = G4OpticalParameters::Instance();

// Cerenkov
op->SetCerenkovMaxPhotonsPerStep(100);       // default: 100
op->SetCerenkovMaxBetaChange(10.0);          // default: 10.0
op->SetCerenkovTrackSecondariesFirst(true);  // default: false

// Scintillation
op->SetScintTrackSecondariesFirst(true);     // default: false
op->SetScintByParticleType(true);            // default: false
op->SetScintFiniteRiseTime(true);            // default: false

// Wavelength shifting
op->SetWLSTimeProfile("delta");              // "delta", "exponential", or "exponential2"
op->SetWLSVerboseTime(false);

// Boundary
op->SetBoundaryInvokeSD(true);               // invoke SD at optical boundaries
op->SetBoundaryVerbosity(0);

// General
op->SetVerboseLevel(0);
op->SetProcessActivation("Cerenkov", true);  // enable/disable specific process
```

## Prerequisites in DetectorConstruction

Optical physics requires material properties and surfaces defined in the
detector construction — `G4OpticalPhysics` only registers the processes;
the user must define:

1. **`G4MaterialPropertiesTable`** attached to each material with optical
   properties (RINDEX at minimum; ABSLENGTH, SCINTILLATIONYIELD,
   SCINTILLATIONTIMECONSTANT, etc. as needed).

2. **`G4OpticalSurface`** on logical boundaries where reflection/refraction
   occurs, with model (unified/glisur), finish (polished/ground/...),
   and type (dielectric_dielectric/dielectric_metal).

3. **`G4LogicalBorderSurface`** or `G4LogicalSkinSurface` to bind the
   optical surface to geometry boundaries.

See `geant4-detector-construction` skill for the interactive workflow for
defining optical materials and surfaces.

## Minimal Optical Property Example

```cpp
// In DetectorConstruction::Construct(), after defining mat_water:

G4MaterialPropertiesTable* mpt = new G4MaterialPropertiesTable();

// Required for Cerenkov:
G4double rindex_energy[] = {2.0*eV, 3.0*eV, 4.0*eV};
G4double rindex_val[]    = {1.33,   1.33,   1.33};   // water
mpt->AddProperty("RINDEX", rindex_energy, rindex_val, 3);

// Optional — needed for absorption:
G4double abs_energy[] = {2.0*eV, 3.0*eV, 4.0*eV};
G4double abs_len[]    = {10*m,   10*m,   10*m};      // very clear water
mpt->AddProperty("ABSLENGTH", abs_energy, abs_len, 3);

mat_water->SetMaterialPropertiesTable(mpt);
```

## Geant4 Optical Examples (from 11.4)

All four optical examples follow the same pattern: `FTFP_BERT`
base + `ReplacePhysics(new G4EmStandardPhysics_option4())` +
`RegisterPhysics(new G4OpticalPhysics())`.

| Example | Focus | Unique G4OpticalParameters |
|---|---|---|
| **OpNovice** | Simplest optical baseline | None (all defaults) |
| **OpNovice2** | Interactive property investigation | None; uses messenger to set material/surface properties at runtime |
| **LXe** | Liquid xenon scintillator + PMTs | `SetWLSTimeProfile("delta")`, `SetScintTrackSecondariesFirst(true)`, `SetCerenkovMaxPhotonsPerStep(100)`, `SetCerenkovMaxBetaChange(10.0)`, `SetCerenkovTrackSecondariesFirst(true)` |
| **wls** | Wavelength-shifting fiber + MPPC | `SetBoundaryInvokeSD(true)` — invokes sensitive detector at optical boundary for MPPC hit recording |

**OpNovice** — Demonstrates the minimal setup. Box of water inside air world.
Uses `G4OpticalPhysics` with all defaults. Cerenkov from charged particles,
scintillation from scintillators, absorption, Rayleigh, and boundary
processes all active. Good starting template.

**OpNovice2** — Same physics setup as OpNovice but adds interactive messenger
commands to set box/world/surface material properties at runtime without
recompilation. Good for exploring optical property effects.

**LXe** — Liquid xenon dark matter detector demonstrator. PMTs around a
scintillating LXe volume. Configures WLS time profile as delta function,
tracks scintillation and Cerenkov secondaries first, and limits Cerenkov
photons per step. Includes reflective sphere and WLS fibers in advanced
macros.

**wls** — Wavelength-shifting fiber simulation. MPPC at fiber end. Uses
`SetBoundaryInvokeSD(true)` to trigger the sensitive detector at optical
boundary interactions (not just absorption). Primary source is a 10 MeV
electron or optical photons. Tracks photon bounces with a configurable
bounce limit to prevent infinite loops.

## Optical + Radioactive Decay + Hadronic

For complete simulations (e.g., dark matter detectors, neutrino experiments):

```cpp
G4VModularPhysicsList* physicsList = new FTFP_BERT_HP;
physicsList->ReplacePhysics(new G4EmStandardPhysics_option4());
auto opticalPhysics = new G4OpticalPhysics();

auto op = G4OpticalParameters::Instance();
op->SetScintTrackSecondariesFirst(true);
op->SetScintByParticleType(true);

physicsList->RegisterPhysics(opticalPhysics);
```

Note: `FTFP_BERT` includes `G4DecayPhysics` internally. If using a modular
approach instead of a reference list, register decay explicitly alongside
the other components (see `references/patterns.md`).
