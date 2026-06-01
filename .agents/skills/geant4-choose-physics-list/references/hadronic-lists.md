# Hadronic Physics Lists

## Pre-built Reference Physics Lists

These combine EM + hadronic + decay into a single package. Register with one
`RegisterPhysics()` call. Source: `geant4/source/physics_lists/lists/`.

| Name | Hadronic Models | Neutron HP | Best For |
|---|---|---|---|
| `FTFP_BERT` | Fritiof string (FTF) + Bertini cascade (BERT) | No | Default HEP, 0–TeV, proton/π/K |
| `FTFP_BERT_HP` | FTF + BERT + NeutronHP | Yes (<20 MeV) | HEP with accurate n-transport |
| `FTFP_BERT_ATL` | FTF + BERT, ATLAS-tuned | No | ATLAS-like HEP |
| `FTFP_BERT_TRV` | FTF + BERT with transition region tuning | No | HEP with finer transition tuning |
| `QGSP_BERT` | QGS + BERT | No | Older string model, similar to FTFP |
| `QGSP_BERT_HP` | QGS + BERT + NeutronHP | Yes | HEP with HP neutrons |
| `QGSP_BIC` | QGS + Binary cascade (BIC) | No | Medium-E nuclear (<10 GeV) |
| `QGSP_BIC_HP` | QGS + BIC + NeutronHP | Yes | Medium-E with HP neutrons |
| `QGSP_BIC_AllHP` | QGS + BIC + NeutronHP + all particles HP | Yes (all) | Medium-E, HP for all particles |
| `FTFP_BIC` | FTF + Binary cascade | No | Alternative medium-E |
| `QBBC` | QGS + BIC + BERT + FTF | No | Comprehensive, wide energy range |
| `Shielding` | Specialized (HP + LEP + QGS) | Yes | Shielding, n-transport, dosimetry |
| `ShieldingLEND` | Shielding + LEND model | Extended | Specialized shielding with LEND |
| `NuBeam` | Neutrino-nucleus interactions | No | Neutrino beam simulations |

## Modular Hadronic Builder Components

When you need a custom mix, register these individually. Source:
`geant4/source/physics_lists/constructors/`.

### Inelastic (high-energy + low-energy cascade)

| Component | High-E Model | Low-E Model |
|---|---|---|
| `G4HadronPhysicsFTFP_BERT` | Fritiof string (FTF) | Bertini cascade (BERT) |
| `G4HadronPhysicsFTFP_BERT_HP` | FTF | BERT + NeutronHP |
| `G4HadronPhysicsFTFP_BIC` | FTF | Binary cascade (BIC) |
| `G4HadronPhysicsQGSP_BERT` | QGS | BERT |
| `G4HadronPhysicsQGSP_BIC` | QGS | BIC |
| `G4HadronPhysicsQGSP_BIC_HP` | QGS | BIC + NeutronHP |
| `G4HadronPhysicsQGSP_BIC_AllHP` | QGS | BIC + HP for all |
| `G4HadronPhysicsShielding` | QGS | LEP + HP |
| `G4HadronInelasticQBBC` | QBBC composite | QBBC composite |
| `G4HadronPhysicsINCLXX` | INCLXX (Liège cascade) | INCLXX |
| `G4HadronPhysicsNuBeam` | Neutrino-nucleus | - |

### Elastic

| Component | Covers |
|---|---|
| `G4HadronElasticPhysics` | Hadron elastic (Chips + high-E models) |
| `G4HadronElasticPhysicsXS` | Hadron elastic with cross-section data |
| `G4HadronElasticPhysicsHP` | Hadron elastic + NeutronHP |
| `G4IonElasticPhysics` | Ion elastic scattering |

### Ions

| Component | Covers |
|---|---|
| `G4IonPhysics` | Ion inelastic (default models) |
| `G4IonPhysicsXS` | Ion inelastic with cross-section data |
| `G4IonPhysicsPHP` | Ion inelastic + ParticleHP |
| `G4IonQMDPhysics` | Ion QMD model |
| `G4IonINCLXXPhysics` | Ion INCLXX model |

### Other

| Component | Covers |
|---|---|
| `G4StoppingPhysics` | Capture/absorption for stopped π-, K-, anti-p |
| `G4NeutronTrackingCut` | Kill neutrons after time/energy threshold |
| `G4DecayPhysics` | Standard particle decay |
| `G4RadioactiveDecayPhysics` | Radioactive ion decay |
| `G4EmExtraPhysics` | Gamma-nuclear, muon-nuclear, synchrotron |
| `G4OpticalPhysics` | Cherenkov, scintillation, absorption, boundary |

### Gamma-Nuclear (Local Constructors)

Geant4 examples often ship local `GammaNuclearPhysics` and
`GammaNuclearPhysicsLEND` constructors. These register gamma-nuclear
(photo-nuclear) reactions:

```cpp
// From Hadr05 — sub-set of G4BertiniElectroNuclearBuilder
RegisterPhysics(new GammaNuclearPhysics("gamma"));          // Bertini-based
RegisterPhysics(new GammaNuclearPhysicsLEND("gamma"));      // LEND-based
```

## Typical Modular Combinations

**Full HEP simulation:**
```cpp
RegisterPhysics(new G4EmStandardPhysics_option3(verb));
RegisterPhysics(new G4HadronPhysicsFTFP_BERT(verb));
RegisterPhysics(new G4HadronElasticPhysics(verb));
RegisterPhysics(new G4StoppingPhysics(verb));
RegisterPhysics(new G4IonPhysics(verb));
RegisterPhysics(new G4DecayPhysics(verb));
```

**With Neutron HP:**
```cpp
RegisterPhysics(new G4HadronElasticPhysicsHP(verb));        // elastic + HP
RegisterPhysics(new G4HadronPhysicsFTFP_BERT_HP(verb));     // inelastic + HP
```

**With radioactive decay:**
```cpp
RegisterPhysics(new G4RadioactiveDecayPhysics(verb));
```

**With gamma-nuclear:**
```cpp
RegisterPhysics(new GammaNuclearPhysics("gamma"));
```

## NeutronHP Notes

- `_HP` variants use evaluated nuclear data libraries (ENDF/B-VII.1, JEFF,
  JENDL, etc.) for neutrons below 20 MeV.
- Requires `G4PARTICLEXSDATA` environment variable.
- HP provides: elastic (with angular distributions), inelastic, capture,
  fission cross-sections.
- Thermal scattering (for moderators like water, graphite, Be) requires
  additional setup via `G4ParticleHPThermalScattering`.
