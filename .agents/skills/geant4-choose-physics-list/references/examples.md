# PhysicsList Examples from Geant4 Distribution

Real-world PhysicsList configurations extracted from Geant4 11.4 examples,
organized by simulation domain. Each entry includes the rationale (from the
example's README) and a condensed physics configuration.

---

## PET / Medical Imaging — Radioactive Decay + Standard EM

**Example:** `basic/B3` (Positron Emission Tomography)
**Rationale:** F18 isotope at rest emits positrons; annihilation gammas (511 keV)
deposit energy in scintillating crystals.

```cpp
// EM + decay + radioactive decay
RegisterPhysics(new G4DecayPhysics());
RegisterPhysics(new G4EmStandardPhysics());
RegisterPhysics(new G4RadioactiveDecayPhysics());
```

**Why this choice:** Standard EM is sufficient for 511 keV gammas. No hadrons
needed. `G4RadioactiveDecayPhysics` handles the F18 positron emission.

---

## Sampling Calorimeter — Full Modular with PhysicsConstructors

**Example:** `extended/hadronic/Hadr05` (sampling calorimeter)
**Rationale:** Demonstrates PhysicsConstructor approach instead of pre-built
G4 physics lists — gives more freedom to register processes. Has proton/pion
beams from MeV to GeV interacting in absorber layers.

```cpp
// Custom ElectromagneticPhysics (readable version of G4EmStandardPhysics_opt3)
RegisterPhysics(new ElectromagneticPhysics());

// Hadronic — modular
RegisterPhysics(new G4HadronElasticPhysicsXS(verb));    // elastic + XS data
RegisterPhysics(new G4HadronPhysicsFTFP_BERT(verb));    // inelastic: FTF+BERT
RegisterPhysics(new G4IonElasticPhysics(verb));          // ion elastic
RegisterPhysics(new G4IonPhysicsXS(verb));               // ion inelastic
RegisterPhysics(new G4StoppingPhysics(verb));            // capture at rest
RegisterPhysics(new GammaNuclearPhysics("gamma"));       // photo-nuclear
RegisterPhysics(new G4DecayPhysics());
RegisterPhysics(new RadioactiveDecayPhysics());

// Custom HP elastic with optional thermal scattering
RegisterPhysics(new HadronElasticPhysicsHP(verb));       // neutron HP + thermal
```

**Why this choice:** Calorimeter needs full hadronic shower development. FTF + BERT
covers the high-energy string regime and low-energy cascade. Gamma-nuclear
handles photo-nuclear reactions from EM showers. Elastic HP + thermal
scattering is needed for accurate low-energy neutron transport.

The custom `ElectromagneticPhysics` is a readable version of
`G4EmStandardPhysics_opt3` with explicit per-particle process registration:

```cpp
// ElectromagneticPhysics::ConstructProcess()
// gamma:  Rayleigh + PhotoElectric + Compton + GammaConversion
// e-:     MSC + Ionisation + Bremsstrahlung
// e+:     MSC + Ionisation + Bremsstrahlung + Annihilation
// mu+-:   MSC + Ionisation + Bremsstrahlung + PairProduction
// proton/pi: MSC + Ionisation
// alpha/He3: MSC + Ionisation + NuclearStopping
// GenericIon: MSC + Ioni(ParametrisedLossModel) + NuclearStopping
// other charged: MSC + Ionisation

G4EmParameters* param = G4EmParameters::Instance();
param->SetStepFunction(0.2, 100 * um);
param->SetStepFunctionMuHad(0.1, 10 * um);
param->SetStepFunctionLightIons(0.1, 10 * um);
param->SetStepFunctionIons(0.1, 1 * um);
```

---

## Cross-Section Measurement — Pure Hadronic (No EM)

**Example:** `extended/hadronic/Hadr03` (total cross-section from mean free path)
**Rationale:** Computes total cross-section by measuring track length to first
interaction. EM processes would introduce "artificial" step-size constraints.

```cpp
// Hadronic only — NO electromagnetic processes
RegisterPhysics(new G4HadronElasticPhysicsXS(verb));      // elastic
RegisterPhysics(new G4HadronPhysicsQGSP_BIC_HP(verb));    // inelastic: QGS+BIC+HP
RegisterPhysics(new G4IonElasticPhysics(verb));
RegisterPhysics(new G4IonPhysicsXS(verb));
RegisterPhysics(new GammaNuclearPhysics("gamma"));

// Cuts: proton cut = 0 (no secondary production cut for protons)
SetCutValue(0. * mm, "proton");
```

**Why this choice:** The measurement needs the incident particle to interact
at the first hadronic interaction point. EM energy loss would split the
track into small steps, breaking the direct cross-section computation.
QGS+BIC is suitable for MeV–GeV hadrons. BIC handles the cascade regime
well for medium-mass targets.

---

## Neutron Physics Only — HP Premium

**Example:** `extended/hadronic/Hadr04` (neutronHP package demonstration)
**Rationale:** Focused evaluation of neutron HP — only neutron processes
registered. All other particles killed.

```cpp
// Custom NeutronHPphysics constructor
// Registers ONLY: neutron elastic (HP), inelastic (HP), capture (HP), fission (HP)
// No EM, no other hadrons, no ions
RegisterPhysics(new NeutronHPphysics());
```

**Why this choice:** This is a testing/benchmarking setup for the HP package.
In a real application, you'd add HP to a full physics list (see Hadr05).

---

## Magnetic Monopole — Exotic Particle Physics

**Example:** `extended/exoticphysics/monopole`
**Rationale:** Simulates energy deposited by a classical magnetic monopole.
Monopole has both electric and magnetic charge; needs dedicated ionisation,
transportation, and step limiter.

```cpp
// Standard physics + custom monopole builder
RegisterPhysics(new FTFP_BERT(verb));
RegisterPhysics(new G4MonopolePhysics("Monopole Physics"));
```

The custom `G4MonopolePhysics` builder:
```cpp
// Defines G4Monopole particle with mass, magnetic charge, electric charge
// ConstructProcess():
//   - Replaces standard transportation with G4MonopoleTransportation
//     (if magnetic charge != 0)
//   - Registers G4hIonisation (if electric charge != 0)
//   - Registers G4mplIonisation (magnetic charge version, custom delta model)
//   - Registers G4StepLimiter
// Binning adapted to monopole mass: emin = mass/20000, emax = max(10TeV, mass*100)
```

**Why this choice:** Monopoles are not in the standard particle table. A custom
`G4VPhysicsConstructor` registers the particle and its unique processes.
FTFP_BERT provides the standard physics for the target material response.

---

## Polarized EM — Toggle Between Standard and Polarized

**Example:** `extended/polarisation/Pol01`
**Rationale:** Computes QED processes with polarization transfer. Two modes:
standard (unpolarized) and polarized (polarized photo-electric, Compton,
pair production, bremsstrahlung, ionization, annihilation).

```cpp
// Base PhysicsList class — uses G4VModularPhysicsList with custom EM
fEmPhysicsList = new PhysListEmPolarized();   // default: polarized

// Toggle via messenger:
//   "standard"  -> delete fEmPhysicsList, new G4EmStandardPhysics()
//   "polarized" -> delete fEmPhysicsList, new PhysListEmPolarized()
```

**Why this choice:** Polarized EM processes are not available as a standard
G4 physics constructor. The example ships a custom `PhysListEmPolarized`
that registers the polarized variants of each EM process. The messenger
allows switching between polarized and standard EM without recompile.

---

## Fast Simulation — Decay Only, No EM

**Example:** `extended/parameterisations/Par02`
**Rationale:** FCC fast simulation — replaces full Geant4 tracking with
parameterized smearing models for tracker, EM cal, and hadronic cal.
Only decay and transportation are active.

```cpp
// Par02PhysicsList extends G4VUserPhysicsList (NOT modular)
// ConstructProcess():
AddTransportation();              // standard tracking
AddParameterisation();            // G4FastSimulationManagerProcess for all particles
ConstructGeneral();               // only G4Decay
// NO electromagnetic processes — fast sim models handle energy deposition
// defaultCutValue = 0.1 * m
```

**Why this choice:** Fast simulation models capture particles at subdetector
entrances and smear their energy/momentum based on resolutions. Full EM
processes would be wasted CPU since the parametrisation models override them.
Only decay is kept for unstable particles.

---

## Optical / Air Shower — EM + Optical

**Example:** `advanced/air_shower` (ULTRA detector)
**Rationale:** Detects Cherenkov light from cosmic ray air showers via Fresnel
lens + PMT. Optical photons (3 eV, ~400 nm) from a plane source reflect off
a surface into the detector.

```cpp
// Modular: EM + Optical + Decay
fEmPhysicsList = new G4EmStandardPhysics();   // default, can switch via messenger
fOpPhysicsList = new G4OpticalPhysics();
fDecayPhysicsList = new G4DecayPhysics();

// ConstructProcess():
AddTransportation();
fEmPhysicsList->ConstructProcess();     // Standard EM
fOpPhysicsList->ConstructProcess();     // Cherenkov + scintillation + absorption
fDecayPhysicsList->ConstructProcess();  // Particle decay
```

**Why this choice:** EM processes are needed for gamma/e- production in air
showers and interactions in the detector. `G4OpticalPhysics` handles
Cherenkov light generation, propagation (absorption, scattering), and
boundary interactions. Decay covers muon decays.

---

## Underground Dark Matter — Livermore EM + Hadronic + Optical

**Example:** `advanced/underground_physics` (DMX liquid xenon detector)
**Rationale:** Single LXe cell for dark matter detection. Simulates scintillation
light from calibration sources (Am241, gammas, alphas, neutrons). Needs
low-energy precision, scintillation physics, and neutron transport.

```cpp
// Extends G4VUserPhysicsList (NOT modular — explicit process registration)
// ConstructEM():
//   gamma: Rayleigh(Livermore) + PhotoElectric(LivermoreModel) +
//          Compton(LivermoreModel) + GammaConversion(BetheHeitler5D)
//   e-:    MSC(UseDistanceToBoundary) + Ionisation(LivermoreModel) + Brems
//   e+:    MSC(UseDistanceToBoundary) + Ionisation + Brems + Annihilation
//   mu+-:  MSC + Ionisation + Brems + PairProduction + Capture
//   p/pi:  MSC + Ionisation(step: 0.2, 50um) + Brems
//   alpha/He3: MSC + Ionisation(step: 0.1, 1um) + NuclearStopping
//   GenericIon: MSC + Ionisation(step: 0.1, 1um) + NuclearStopping
//   other charged: MSC + Ionisation

// ConstructHad():
//   Elastic: Chips + HP (for neutrons < 20 MeV)
//   Inelastic: FTF(string, high-E) + BERT(cascade, <10 GeV) + PreCompound
//   Capture for π-, K-, anti-p

// ConstructOp():
//   G4Scintillation (track secondaries first, by particle type)
//   G4OpAbsorption
//   G4OpBoundaryProcess

// EM params:
G4EmParameters* param = G4EmParameters::Instance();
param->SetMaxEnergy(100 * GeV);
param->SetNumberOfBinsPerDecade(20);
param->SetMscStepLimitType(fMinimal);
param->SetFluo(true);
param->SetPixe(true);
param->SetAuger(true);
```

**Why this choice:** Dark matter searches need precision at low energies
(~keV). Livermore models provide the best low-energy EM cross-sections.
Scintillation in LXe is the primary signal. Neutrons are a key background —
HP models give accurate neutron transport. Muon-induced backgrounds
motivate muon physics. Minimal MSC is used for speed in a large detector
volume.

---

## Microelectronics — Region-Based Physics Switching

**Example:** `advanced/microelectronics`
**Rationale:** 5 MeV proton in silicon. Standard EM in World, MicroElec
models in Target (declared as G4Region). Tracks energy deposition at
nanometer scale in semiconductor devices.

```cpp
// Extends G4VUserPhysicsList
// World region (standard EM):
//   e-:    G4eMultipleScattering(UrbanMscModel) + G4eIonisation(MollerBhabha)
//   proton: G4hMultipleScattering(UrbanMscModel) + G4hIonisation(Bragg+BetheBloch)
//   ion:    G4hMultipleScattering(UrbanMscModel) + G4ionIonisation(BraggIon+BetheBloch)

// Target region (MicroElec — G4EmConfigurator):
//   e-:    Standard EM inactivated below 100 MeV
//          G4MicroElecElasticModel activated (0 – 100 MeV)
//          G4MicroElecInelasticModel activated (16.7 eV – 100 MeV)
//          G4ElectronCapture kills e- below 16.7 eV in Target

//   proton: Standard EM inactivated
//           G4MicroElecInelasticModel activated (50 keV – 10 GeV)
//           DummyModel above 10 GeV (punch-through)

//   ion:    Standard EM inactivated
//           G4MicroElecInelasticModel activated (50 keV – 10 GeV)
```

**Why this choice:** `G4EmConfigurator` with `SetExtraEmModel()` allows
region-specific physics models. Standard EM covers the bulk transport;
MicroElec models handle detailed low-energy interactions in the device
volume. This is the pattern for multi-scale problems where resolution
requirements differ by region.

---

## DNA / Ultra-High Dose Rate — DNA Physics + Chemistry

**Example:** `extended/medical/dna/UHDR`
**Rationale:** Mesoscopic chemistry + IRT-syn for UHDR simulations. Periodic
boundary conditions for chemical molecules.

```cpp
RegisterPhysics(new G4EmDNAPhysics_option2());
// + EmDNAChemistry for chemical stage
// + PeriodicBoundaryPhysics for bouncing molecules on volume borders
```

**Why this choice:** Geant4-DNA provides eV-scale track structure in liquid
water. `_option2` selects the recommended DNA physics variant. Chemistry
constructor adds water radiolysis species. Periodic boundaries simulate
infinite medium for chemistry.

---

## Decision Reference by Domain

| Domain | Typical Physics | Examples |
|---|---|---|
| PET/SPECT | `G4EmStandardPhysics` + `G4DecayPhysics` + `G4RadioactiveDecayPhysics` | B3, doiPET |
| Gamma spectroscopy | `G4EmPenelopePhysics` or `G4EmLivermorePhysics` | underground_physics |
| Calorimetry | `G4EmStandardPhysics_option3` + FTFP_BERT hadronics | Hadr05 |
| Cross-section measurement | Hadronic only, no EM | Hadr03 |
| Proton/ion therapy | `G4EmStandardPhysics_option4` + modular hadronics | hadrontherapy |
| Neutron shielding | `Shielding` or `FTFP_BERT_HP` | Hadr04 |
| Space radiation | `G4EmStandardPhysics_SpacePhysics` variant | xray_SiliconPoreOptics, xray_TESdetector |
| Optical/Cherenkov | EM standard + `G4OpticalPhysics` | air_shower |
| Dark matter / low BG | `G4EmLivermorePhysics` + full hadronics + HP + optical | underground_physics |
| Microelectronics | Standard EM (World) + MicroElec (Target region) | microelectronics |
| Nanodosimetry | `G4EmDNAPhysics` | dna/cellularPhantom |
| Polarized beams | Custom polarized EM constructor | Pol01 |
| Fast simulation | Decay only + `G4FastSimulationManagerProcess` | Par02 |
| Monopole/exotic | Standard list + custom `G4VPhysicsConstructor` | monopole |
