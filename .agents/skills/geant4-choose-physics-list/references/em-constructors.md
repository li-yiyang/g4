# EM Physics Constructors

Geant4 provides physics constructor classes that bundle EM processes for
gamma, e-/e+, muons, hadrons, and ions. Each constructor sets different
models, step limitation strategies, and energy ranges.

## Constructor Reference Table

| Constructor | Speed | Accuracy | MSC Model (e+-) | RangeFactor | Bins/decade | Special Features |
|---|---|---|---|---|---|---|
| `G4EmStandardPhysics_option1` | Fastest | Low | Minimal | 0.2 | 7 | No Rayleigh, PEEffectFluoModel, ApplyCuts, `G4TransportationWithMsc` |
| `G4EmStandardPhysics_option2` | Fast | Moderate | Minimal | 0.2 | 7 | No Rayleigh, PEEffectFluoModel |
| `G4EmStandardPhysics` | Medium | Standard | WentzelVI+Coulomb | 0.04 | 7 | LivermorePhotoElectric, Rayleigh <1 MeV, GammaGeneralProcess |
| `G4EmStandardPhysics_option3` | Medium | High | UrbanMsc (all) | 0.04 | 20 | Fluorescence, nuclear stopping, KleinNishina, 10 eV low limit, LindhardSorensen |
| `G4EmStandardPhysics_option4` | Slower | Highest | Goudsmit-Saunderson + WentzelVI | 0.08 | 20 | 5D gamma conv, PenelopeIonisation(e+- <100 keV), Generator2BS, ePairProduction, Scin=3 |
| `G4EmLivermorePhysics` | Slower | Highest | Goudsmit-Saunderson + WentzelVI | 0.08 | 20 | Livermore DB for gamma/e-, BetheHeitler5D, fluorescence, PenelopeIonisation |
| `G4EmLowEPPhysics` | Slower | Highest | - | - | 20 | Polarized gamma (Livermore DB), LowEPCompton, BetheHeitler5D, LindhardSorensen |
| `G4EmPenelopePhysics` | Slower | Highest | Goudsmit-Saunderson + WentzelVI | 0.08 | 20 | Penelope2008 models for e-,e+,gamma; fluorescence; nuclear stopping |
| `G4EmDNAPhysics` | Slowest | Specialized | - | - | - | Geant4-DNA track structure in liquid water, eV-scale |
| `G4EmStandardPhysicsGS` | Medium | Experimental | Goudsmit-Saunderson | - | 7 | GS MSC on top of default EM |
| `G4EmStandardPhysicsWVI` | Medium | Experimental | UrbanMsc+WentzelVI | - | 7 | Experimental WentzelVI variant |
| `G4EmStandardPhysicsSS` | Slow | Experimental | Single scattering | - | 7 | No MSC — single Coulomb scattering for all particles |

## Step Limitation Types

MSC step limitation is controlled by `G4MscStepLimitType`:

| Type | Description | Use |
|---|---|---|
| `fMinimal` | Simplified step limitation | option1, option2 — fast |
| `fUseSafety` | Default safety-based | `G4EmStandardPhysics` default |
| `fUseDistanceToBoundary` | Advanced, requires `skin > 0` | option3, option4 — high accuracy, no B-field |
| `fUseSafetyPlus` | Advanced, works with B-field | Livermore, Penelope — highest accuracy |

## Key Model Details

### Default (`G4EmStandardPhysics`)
- Gamma: `G4LivermorePhotoElectricModel`, `G4KleinNishinaCompton`, `G4PairProductionRelModel`, `G4LivermoreRayleighModel` (below 1 MeV)
- e-/e+: WentzelVI + eCoulombScattering MSC (<100 MeV uses UrbanMscModel)
- `G4GammaGeneralProcess` enabled
- Tables: 100 eV to 100 TeV, 7 bins/decade
- `RangeFactor = 0.04`

### option3
- Urban MSC for all charged particles
- `G4KleinNishinaModel` for Compton (alternative)
- Fluorescence, Auger, PIXE enabled
- Nuclear stopping enabled
- `G4LindhardSorensenIonModel` for ion ionisation
- `G4ePairProduction` for e-/e+
- Tables: 10 eV low-energy limit, 20 bins/decade

### option4
- Goudsmit-Saunderson MSC below 100 MeV for e+-
- WentzelVI + eCoulombScattering MSC above
- `UseSafetyPlus` step limitation, `Scin = 3`
- `G4BetheHeitler5DModel` for gamma conversion
- `G4PenelopeIonisationModel` for e+- below 100 keV
- `G4Generator2BS` angular generator for bremsstrahlung
- `G4ePairProduction` for e-/e+

### Livermore
- Livermore evaluated data libraries for photo-electric, Compton, Rayleigh
- `G4BetheHeitler5DModel` for gamma conversion
- `G4Generator2BS` angular generator for bremsstrahlung
- `G4IonParameterisedLossModel` for ion ionisation
- Fluorescence, Auger, PIXE enabled
- Nuclear stopping enabled
- `G4LindhardSorensenIonModel` for ion ionisation

### Penelope
- Penelope2008 models: photo-electric, Compton, Rayleigh, gamma conversion, ionisation, bremsstrahlung
- Good for medical physics applications
- Same MSC setup as Livermore

### DNA
- Geant4-DNA processes for nanoscale track structure in liquid water
- Default upper energy: 300 MeV
- Configurable via `G4EmDNAPhysics_option2` through `_option8`
- Combined with standard EM for particles/energies outside DNA range
- Includes DNA chemistry (`EmDNAChemistry`) for chemical stage simulation

### SS (Single Scattering)
- Replaces multiple scattering with single Coulomb scattering models
- For leptons/hadrons: `G4eCoulombScatteringModel`
- For ions: `G4IonCoulombScatteringModel`
- Much slower; use only when explicit angular distributions are critical

## EM Parameters (G4EmParameters)

Key parameters settable via `G4EmParameters::Instance()`:

```
SetFluo(bool)           — Enable/disable fluorescence
SetAuger(bool)          — Enable/disable Auger electron emission
SetPixe(bool)           — Enable/disable PIXE
SetMscStepLimitType(...)  — fMinimal / fUseSafety / fUseDistanceToBoundary / fUseSafetyPlus
SetMscRangeFactor(double) — RangeFactor for MSC (default 0.04)
SetNumberOfBinsPerDecade(int) — Physics table granularity (default 7)
SetMinEnergy(double)     — Low-energy limit for tables (default 100 eV)
SetMaxEnergy(double)     — High-energy limit for tables (default 100 TeV)
SetStepFunction(double dRoverRange, double finalRange) — Stepping function
SetStepFunctionMuHad(double, double)  — Muon/hadron stepping
SetStepFunctionLightIons(double, double)
SetStepFunctionIons(double, double)
```

## Usage in Modular Physics List

```cpp
RegisterPhysics(new G4EmStandardPhysics(verbosity));
```
or with a specific option:
```cpp
RegisterPhysics(new G4EmStandardPhysics_option4(verbosity));
```
