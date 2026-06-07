---
name: geant4-particles
description: >
  Load when the user wants to look up Geant4 particle definitions, PDG codes,
  static access methods, or particle gun setup.
metadata:
  pattern: tool-wrapper
  domain: geant4
---

# Geant4 Particles

Reference for built-in Geant4 particles: PDG encodings, static access methods, and construction patterns.

## Core Concepts

- `G4ParticleDefinition` — static properties (mass, charge, spin, lifetime)
- `G4DynamicParticle` — runtime kinematics (energy, momentum, polarization)
- `G4Track` — spatiotemporal tracking (position, step, volume)

Each built-in particle has a singleton, accessed via a static method. Heavy ions are created dynamically via `G4IonTable`.

## ConstructParticle()

All particles appearing in simulation MUST be constructed. Use category constructors or individual static methods:

```cpp
#include "G4BosonConstructor.hh"  // + Lepton, Meson, Baryon, Ion, Shortlived

void MyPhysicsList::ConstructParticle() {
    G4BosonConstructor b; b.ConstructParticle();
    G4LeptonConstructor l; l.ConstructParticle();
    // ... etc
    // Or individually:
    G4Gamma::GammaDefinition();
    G4Electron::ElectronDefinition();
}
```

## Common Particles — Quick Reference

### Bosons

| Particle | Static Method | PDG | Mass |
|----------|--------------|-----|------|
| gamma | `G4Gamma::GammaDefinition()` | 22 | 0 |
| optical photon | `G4OpticalPhoton::OpticalPhotonDefinition()` | 0 | 0 |
| geantino | `G4Geantino::GeantinoDefinition()` | 0 | 0 |

### Leptons

| Particle | Static Method | PDG | Mass (MeV) | Charge |
|----------|--------------|-----|------------|--------|
| e- | `G4Electron::ElectronDefinition()` | 11 | 0.511 | -1 |
| e+ | `G4Positron::PositronDefinition()` | -11 | 0.511 | +1 |
| mu- | `G4MuonMinus::MuonMinusDefinition()` | 13 | 105.66 | -1 |
| mu+ | `G4MuonPlus::MuonPlusDefinition()` | -13 | 105.66 | +1 |

### Mesons

| Particle | Static Method | PDG | Mass (MeV) | Lifetime |
|----------|--------------|-----|------------|----------|
| pi+ | `G4PionPlus::PionPlusDefinition()` | 211 | 139.57 | 26 ns |
| pi- | `G4PionMinus::PionMinusDefinition()` | -211 | 139.57 | 26 ns |
| pi0 | `G4PionZero::PionZeroDefinition()` | 111 | 134.98 | 85 as |
| kaon+ | `G4KaonPlus::KaonPlusDefinition()` | 321 | 493.68 | 12.4 ns |
| kaon0L | `G4KaonZeroLong::KaonZeroLongDefinition()` | 130 | 497.61 | 51.2 ns |

For full meson/baryon tables (J/psi, D, B, sigma, xi, omega, delta), see `references/particle-tables.md`.

### Baryons

| Particle | Static Method | PDG | Mass (MeV) |
|----------|--------------|-----|------------|
| proton | `G4Proton::ProtonDefinition()` | 2212 | 938.27 |
| neutron | `G4Neutron::NeutronDefinition()` | 2112 | 939.57 |
| alpha | `G4Alpha::AlphaDefinition()` | — | 3727.38 |
| deuteron | `G4Deuteron::DeuteronDefinition()` | — | 1875.61 |
| triton | `G4Triton::TritonDefinition()` | — | 2809.43 |

### Ions (G4IonConstructor)

Heavy ions via `G4IonTable`:

```cpp
#include "G4IonTable.hh"
G4ParticleDefinition* ion = G4IonTable::GetIonTable()->GetIon(Z, A, 0.);
```

In macros: `/gun/particle ion` then `/gun/ion Z A Q E`

### Virtual Particles

| Particle | Use |
|----------|-----|
| geantino | Non-interacting test particle for geometry checks |
| charged geantino | Non-interacting charged (transports with B-field) |
| optical photon | Scintillation/Cherenkov (∼eV, separate from gamma) |

## Finding Particles

```cpp
#include "G4ParticleTable.hh"
auto* pt = G4ParticleTable::GetParticleTable();
pt->FindParticle("gamma");    // by name
pt->FindParticle(11);         // by PDG (electron)
pt->FindParticle(-11);        // by PDG (positron)
```

## G4ParticleGun

```cpp
auto* gun = new G4ParticleGun(1);
gun->SetParticleDefinition(G4Gamma::GammaDefinition());                          // by class
gun->SetParticleDefinition(G4ParticleTable::GetParticleTable()->FindParticle(11)); // by PDG
```

In macros: `/gun/particle gamma`, `/gun/particle e-`, `/gun/particle proton`, etc.

## Common Mistakes

| Mistake | Fix |
|---------|-----|
| Not constructing secondaries | All particles from physics processes must be constructed |
| Using `G4Electron` for positron | Use `G4Positron::PositronDefinition()` (PDG -11) |
| Creating heavy ions via static method | Use `G4IonTable::GetIon(Z, A, E)` or `/gun/ion` |
| Optical photon as gamma | Optical photons (∼eV) use `G4OpticalPhoton`, separate from gamma |
