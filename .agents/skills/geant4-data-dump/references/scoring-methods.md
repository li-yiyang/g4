# Score and Hit Collection Methods

Reference: Geant4 User Guide § Detector Definition and Response → Hits

Three paths for collecting data from sensitive volumes, from simplest to most
configurable.

---

## Path 1: Sensitive Detector + Hit Class

Full control over what gets stored. You define a `G4VHit` subclass, a
`G4VSensitiveDetector` subclass, and assign the SD to one or more
`G4LogicalVolume`s. Hits are retrieved in `EventAction::EndOfEventAction`.

### Hit class boilerplate

```cpp
// MyHit.hh
#ifndef MYHIT
#define MYHIT

#include <G4VHit.hh>
#include <G4THitsCollection.hh>
#include <G4Allocator.hh>
#include <G4ThreeVector.hh>

class MyHit : public G4VHit {
public:
    MyHit() = default;
    ~MyHit() override = default;
    inline void* operator new(size_t);
    inline void operator delete(void*);
    void Print() override;

    G4double fEdep = 0.;
    G4double fTime = 0.;
    G4int fTrackID = -1;
    G4int fCopyNo = -1;
    G4ThreeVector fPos;
    G4String fParticleName;
};

using MyHitsCollection = G4THitsCollection<MyHit>;
extern G4ThreadLocal G4Allocator<MyHit>* MyHitAllocator;

inline void* MyHit::operator new(size_t) {
    if (!MyHitAllocator) MyHitAllocator = new G4Allocator<MyHit>;
    return (void*)MyHitAllocator->MallocSingle();
}
inline void MyHit::operator delete(void* hit) {
    MyHitAllocator->FreeSingle((MyHit*)hit);
}
#endif
```

### Sensitive Detector implementation

```cpp
// MySD.hh
#include <G4VSensitiveDetector.hh>
#include "MyHit.hh"

class MySD : public G4VSensitiveDetector {
public:
    MySD(const G4String& name) : G4VSensitiveDetector(name) {
        collectionName.insert("MyHitsCollection");
    }
    void Initialize(G4HCofThisEvent* hce) override {
        fHitsCollection = new MyHitsCollection(GetName(), "MyHitsCollection");
        G4int hcid = G4SDManager::GetSDMpointer()->GetCollectionID(GetName() + "/" + "MyHitsCollection");
        hce->AddHitsCollection(hcid, fHitsCollection);
    }
    G4bool ProcessHits(G4Step* step, G4TouchableHistory*) override {
        auto* hit = new MyHit;
        hit->fEdep = step->GetTotalEnergyDeposit();
        hit->fTime = step->GetPreStepPoint()->GetGlobalTime();
        hit->fTrackID = step->GetTrack()->GetTrackID();
        hit->fPos = step->GetPreStepPoint()->GetPosition();
        hit->fCopyNo = step->GetPreStepPoint()->GetTouchable()->GetCopyNumber();
        hit->fParticleName = step->GetTrack()->GetParticleDefinition()->GetParticleName();
        fHitsCollection->insert(hit);
        return true;
    }
    void EndOfEvent(G4HCofThisEvent*) override {}
private:
    MyHitsCollection* fHitsCollection = nullptr;
};
```

### Registration in DetectorConstruction

```cpp
#include "MySD.hh"
void DetectorConstruction::ConstructSDandField() {
    auto* sd = new MySD("/myDet/mySD");
    G4SDManager::GetSDMpointer()->AddNewDetector(sd);
    logic_myVolume->SetSensitiveDetector(sd);
}
```

### Retrieving hits in EventAction

```cpp
void EventAction::EndOfEventAction(const G4Event* event) {
    G4HCofThisEvent* hce = event->GetHCofThisEvent();
    if (!hce) return;
    G4int coll_id = G4SDManager::GetSDMpointer()
        ->GetCollectionID("/myDet/mySD/MyHitsCollection");
    auto* hc = static_cast<MyHitsCollection*>(hce->GetHC(coll_id));
    if (!hc) return;
    for (size_t i = 0; i < hc->entries(); i++) {
        auto* hit = (*hc)[i];
        // Write hit data to output...
    }
}
```

---

## Path 2: G4MultiFunctionalDetector + Primitive Scorers

Pre-built scorers for common quantities. No custom hit class needed.
Results stored in `G4THitsMap<G4double>` keyed by copy number.

### Setup in DetectorConstruction

```cpp
#include <G4MultiFunctionalDetector.hh>
#include <G4PSEnergyDeposit.hh>
#include <G4PSTrackLength.hh>
#include <G4SDParticleFilter.hh>

void DetectorConstruction::ConstructSDandField() {
    auto* det = new G4MultiFunctionalDetector("myMFD");
    det->RegisterPrimitive(new G4PSEnergyDeposit("eDep"));
    det->RegisterPrimitive(new G4PSTrackLength("trackLength"));

    auto* gamma_filter = new G4SDParticleFilter("gammaFilter", "gamma");
    auto* n_step = new G4PSNofStep("nStepGamma");
    n_step->SetFilter(gamma_filter);
    det->RegisterPrimitive(n_step);

    G4SDManager::GetSDMpointer()->AddNewDetector(det);
    logic_myVolume->SetSensitiveDetector(det);
}
```

### Retrieving in EventAction

```cpp
void EventAction::EndOfEventAction(const G4Event* event) {
    G4HCofThisEvent* hce = event->GetHCofThisEvent();
    if (!hce) return;
    G4int coll_id = G4SDManager::GetSDMpointer()
        ->GetCollectionID("myMFD/eDep");
    auto* evt_map = static_cast<G4THitsMap<G4double>*>(hce->GetHC(coll_id));

    for (auto& [copy_nb, val_ptr] : *evt_map->GetMap()) {
        G4double edep = *val_ptr;
        // copy_nb is the physical volume copy number
    }
}
```

### Built-in Primitive Scorers

| Scorer Class | `/score` Macro Name | Description |
|-------------|---------------------|-------------|
| `G4PSEnergyDeposit` | `energyDeposit` | Sum of energy deposits (MeV) |
| `G4PSDoseDeposit` | `doseDeposit` | Energy deposit / cell mass (Gy) |
| `G4PSTrackLength` | `trackLength` | Sum of step lengths in volume (mm) |
| `G4PSPassageTrackLength` | `passageTrackLength` | Track length for passing tracks only |
| `G4PSCellFlux` | `cellFlux` | Track length / volume (cm⁻²) |
| `G4PSPassageCellFlux` | `passageCellFlux` | Cell flux for passing tracks only |
| `G4PSFlatSurfaceCurrent` | `flatSurfaceCurrent` | Surface current on -Z Box face |
| `G4PSFlatSurfaceFlux` | `flatSurfaceFlux` | Surface flux on -Z Box face |
| `G4PSSphereSurfaceCurrent` | `sphereSurfaceCurrent` | Sphere inner surface current |
| `G4PSNofStep` | `nOfStep` | Number of steps in volume |
| `G4PSNofSecondary` | `nOfSecondary` | Secondaries created in volume |
| `G4PSNofTrack` | `nOfTrack` | Number of tracks entering volume |
| `G4PSPassageCurrent` | `passageCellCurrent` | Number of passing tracks |
| `G4PSMinKinEAtGeneration` | — | Minimum KE at creation |
| `G4PSCellCharge` | `cellCharge` | Deposited charge (e+) |
| `G4PSPopulation` | `population` | Unique tracks in volume per event |

### Built-in Filters

| Filter Class | `/score` Macro Name | Description |
|--------------|---------------------|-------------|
| `G4SDParticleFilter` | `particle` | Accept registered particle(s) |
| `G4SDChargedFilter` | `charged` | Accept all charged particles |
| `G4SDNeutralFilter` | `neutral` | Accept all neutral particles |
| `G4SDKineticEnergyFilter` | — | Accept tracks in [EKmin, EKmax] |
| `G4SDParticleWithEnergyFilter` | — | Particle name + EK range |

---

## Path 3: Command-Based Scoring

No C++ code beyond activating `G4ScoringManager` in `main()`. All
configuration via `/score/*` UI commands in a macro file.

### Activation in main()

```cpp
#include <G4ScoringManager.hh>
int main(int argc, char** argv) {
    auto* run_mana = new G4RunManager;
    G4ScoringManager::GetScoringManager();
    // ...
}
```

### Example macro

```
/score/create/boxMesh boxMesh_1
/score/mesh/boxSize 100. 100. 100. cm
/score/mesh/nBin 30 30 30
/score/quantity/energyDeposit eDep
/score/quantity/nOfStep nOfStepGamma
/score/filter/particle gammaFilter gamma
/score/close
/run/beamOn 1000
/score/dumpAllQuantitiesToFile boxMesh_1 scores.csv
```

Output is CSV by default. Default score writer can be replaced via
`G4VScoreWriter` subclass.

Graphical output via `/score/drawProjection` and `/score/drawColumn`.

### Fill 1D histogram from scoring

```
/score/fill1D <histID> <volName> <primName> [<copNo>]
```

Requires histogram pre-defined via `/analysis/h1/create`.
