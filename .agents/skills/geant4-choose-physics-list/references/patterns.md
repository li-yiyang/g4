# PhysicsList Code Patterns

All patterns use `G4VModularPhysicsList` with `RegisterPhysics()`. The header
follows the same skeleton for all patterns — only the constructor includes
differ.

## Header Skeleton

```cpp
#ifndef PHYSICSLIST
#define PHYSICSLIST

#include <G4VModularPhysicsList.hh>

class PhysicsList : public G4VModularPhysicsList
{
public:
  PhysicsList();
  virtual ~PhysicsList();
  virtual void SetCuts();
};

#endif
```

## Pattern 1: EM Only

```cpp
#include "PhysicsList.hh"
#include <G4EmStandardPhysics_option4.hh>

PhysicsList::PhysicsList() : G4VModularPhysicsList()
{
  G4int verb = 1;
  SetVerboseLevel(verb);
  RegisterPhysics(new G4EmStandardPhysics_option4(verb));
}

PhysicsList::~PhysicsList() {}

void PhysicsList::SetCuts() { SetCutsWithDefault(); }
```

## Pattern 2: Pre-built Reference List

```cpp
#include "PhysicsList.hh"
#include <FTFP_BERT.hh>

PhysicsList::PhysicsList() : G4VModularPhysicsList()
{
  G4int verb = 1;
  SetVerboseLevel(verb);
  RegisterPhysics(new FTFP_BERT(verb));
}

PhysicsList::~PhysicsList() {}

void PhysicsList::SetCuts() { SetCutsWithDefault(); }
```

## Pattern 3: Modular EM + Hadronic

```cpp
#include "PhysicsList.hh"
#include <G4EmStandardPhysics_option3.hh>
#include <G4HadronPhysicsFTFP_BERT.hh>
#include <G4HadronElasticPhysics.hh>
#include <G4StoppingPhysics.hh>
#include <G4IonPhysics.hh>
#include <G4DecayPhysics.hh>

PhysicsList::PhysicsList() : G4VModularPhysicsList()
{
  G4int verb = 1;
  SetVerboseLevel(verb);

  RegisterPhysics(new G4EmStandardPhysics_option3(verb));
  RegisterPhysics(new G4HadronPhysicsFTFP_BERT(verb));
  RegisterPhysics(new G4HadronElasticPhysics(verb));
  RegisterPhysics(new G4StoppingPhysics(verb));
  RegisterPhysics(new G4IonPhysics(verb));
  RegisterPhysics(new G4DecayPhysics(verb));
}

PhysicsList::~PhysicsList() {}

void PhysicsList::SetCuts() { SetCutsWithDefault(); }
```

## Pattern 4: Modular EM + Hadronic + Radioactive Decay + Optical

```cpp
#include "PhysicsList.hh"
#include <G4EmStandardPhysics_option3.hh>
#include <G4HadronPhysicsFTFP_BERT.hh>
#include <G4HadronElasticPhysics.hh>
#include <G4StoppingPhysics.hh>
#include <G4IonPhysics.hh>
#include <G4DecayPhysics.hh>
#include <G4RadioactiveDecayPhysics.hh>
#include <G4OpticalPhysics.hh>

PhysicsList::PhysicsList() : G4VModularPhysicsList()
{
  G4int verb = 1;
  SetVerboseLevel(verb);

  RegisterPhysics(new G4EmStandardPhysics_option3(verb));
  RegisterPhysics(new G4HadronPhysicsFTFP_BERT(verb));
  RegisterPhysics(new G4HadronElasticPhysics(verb));
  RegisterPhysics(new G4StoppingPhysics(verb));
  RegisterPhysics(new G4IonPhysics(verb));
  RegisterPhysics(new G4DecayPhysics(verb));
  RegisterPhysics(new G4RadioactiveDecayPhysics(verb));
  RegisterPhysics(new G4OpticalPhysics(verb));
}

PhysicsList::~PhysicsList() {}

void PhysicsList::SetCuts() { SetCutsWithDefault(); }
```

## Pattern 5: With Custom Cuts

```cpp
void PhysicsList::SetCuts()
{
  defaultCutValue = 0.1 * mm;
  SetCutsWithDefault();

  // Per-particle overrides:
  // SetCutValue(0.1 * mm, "gamma");
  // SetCutValue(0.1 * mm, "e-");
  // SetCutValue(0.0 * mm, "proton");  // no cut for protons

  if (verboseLevel > 0) DumpCutValuesTable();
}
```

## Pattern 6: PhysicsConstructor (Low-Level)

When a custom physics constructor is needed (e.g., for custom hadronic models),
extend `G4VPhysicsConstructor`:

```cpp
// MyEMPhysics.hh
#ifndef MY_EM_PHYSICS
#define MY_EM_PHYSICS
#include <G4VPhysicsConstructor.hh>

class MyEMPhysics : public G4VPhysicsConstructor
{
public:
  MyEMPhysics() : G4VPhysicsConstructor("EM") { SetPhysicsType(bElectromagnetic); }
  void ConstructParticle() override {}  // particles already defined
  void ConstructProcess() override;
};
#endif

// MyEMPhysics.cc — manual process registration
#include "MyEMPhysics.hh"
#include <G4PhysicsListHelper.hh>
#include <G4GammaConversion.hh>
#include <G4ComptonScattering.hh>
#include <G4PhotoElectricEffect.hh>
// ... etc

void MyEMPhysics::ConstructProcess()
{
  G4PhysicsListHelper* ph = G4PhysicsListHelper::GetPhysicsListHelper();
  auto pIt = GetParticleIterator();
  pIt->reset();
  while ((*pIt)()) {
    G4ParticleDefinition* p = pIt->value();
    if      (p->GetParticleName() == "gamma")
      ph->RegisterProcess(new G4PhotoElectricEffect, p);  // etc
    else if (p->GetParticleName() == "e-")
      ph->RegisterProcess(new G4eIonisation, p);           // etc
    // ...
  }
}
```

## Range Cut Quick Reference

| Cut Value | Typical Use | Speed Impact |
|---|---|---|
| 1.0 mm | Large calorimeters, fast scans | Fastest |
| 0.7 mm | Geant4 default, general purpose | Balanced |
| 0.1 mm | High precision, medical, detector response | Moderate |
| 0.01 mm (10 μm) | X-ray fluorescence, low-E detail | Slow |
| 0.001 mm (1 μm) | Microdosimetry, nanoscale | Slowest |

Note: the effective minimum in standard EM is 990 eV. To go lower, call:
```cpp
G4ProductionCutsTable::GetProductionCutsTable()->SetEnergyRange(100*eV, 1*GeV);
```
or the UI command: `/cuts/setLowEdge 100 eV`
