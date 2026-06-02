# G4VHit, G4VSensitiveDetector — API Reference

Based on Geant4 11.4 Book for Application Developers, Hits chapter.
Source: https://geant4-userdoc.web.cern.ch/UsersGuides/ForApplicationDeveloper/html/Detector/hit.html

---

## G4VHit

Abstract base class for hits. Inherit from this to create concrete hit classes.

### Mandatory Overrides

```cpp
class MyHit : public G4VHit {
public:
    MyHit();
    ~MyHit() override;

    // Memory management (required)
    inline void* operator new(size_t);
    inline void  operator delete(void*);

    // G4VHit overrides
    void Draw() override;    // Can be empty; used for visualization
    void Print() override;   // For debug output
    G4bool operator==(const MyHit&) const;  // Equality comparison

    // Your data members + getters/setters
};
```

### Allocator Boilerplate

Every concrete hit class **must** declare a thread-local allocator and
implement `operator new`/`operator delete`:

```cpp
// In header (inside class):
inline void* MyHit::operator new(size_t)
{
    if (!MyHitAllocator)
        MyHitAllocator = new G4Allocator<MyHit>;
    return (void*)MyHitAllocator->MallocSingle();
}

inline void MyHit::operator delete(void* hit)
{
    MyHitAllocator->FreeSingle((MyHit*)hit);
}

// In header (global scope):
using MyHitsCollection = G4THitsCollection<MyHit>;
extern G4ThreadLocal G4Allocator<MyHit>* MyHitAllocator;

// In source file:
G4ThreadLocal G4Allocator<MyHit>* MyHit::MyHitAllocator = nullptr;
```

### Data to Store in a Hit

Common choices from `G4Step`:

| Data | Source | Method |
|------|--------|--------|
| Energy deposit | Track energy lost in step | `step->GetTotalEnergyDeposit()` |
| Position (global) | Post-step point | `step->GetPostStepPoint()->GetPosition()` |
| Position (local) | Touchable transform | `touchable->GetHistory()->GetTopTransform().TransformPoint(worldPos)` |
| Time | Pre-step point | `step->GetPreStepPoint()->GetGlobalTime()` |
| Track ID | Track identity | `step->GetTrack()->GetTrackID()` |
| Volume copy number | Touchable | `step->GetPreStepPoint()->GetTouchable()->GetCopyNumber()` |
| PDG charge | Track definition | `step->GetTrack()->GetDefinition()->GetPDGCharge()` |
| Step length | Step geometry | `step->GetStepLength()` |

---

## G4THitsCollection

Template class for storing hits. Derives from `G4VHitsCollection`.

```cpp
using MyHitsCollection = G4THitsCollection<MyHit>;
```

Methods:
- `insert(MyHit*)` — add a hit
- `operator[](size_t)` — access by index (returns `MyHit*`)
- `entries()` — number of hits
- `GetHit(size_t)` — access by index (returns `G4VHit*`, cast needed)
- `GetSize()` — same as `entries()`

---

## G4VSensitiveDetector

Abstract base class for sensitive detectors. Three key virtual methods:

### Constructor

```cpp
MySD::MySD(const G4String& name, const G4String& hitsCollectionName)
  : G4VSensitiveDetector(name)
{
    collectionName.insert(hitsCollectionName);
}
```

The `collectionName.insert(...)` **must** be called so `G4SDManager`
can resolve the hit collection by name later.

### Initialize(G4HCofThisEvent* hce)

Called at the **start of each event**. Create the hits collection and
register it with the event.

```cpp
void MySD::Initialize(G4HCofThisEvent* hce)
{
    fHitsCollection = new MyHitsCollection(SensitiveDetectorName, collectionName[0]);
    G4int hcID = G4SDManager::GetSDMpointer()->GetCollectionID(collectionName[0]);
    hce->AddHitsCollection(hcID, fHitsCollection);
}
```

### ProcessHits(G4Step*, G4TouchableHistory*)

Called on **every step** in the sensitive volume. Extract data from the
step and store it in hits.

```cpp
G4bool MySD::ProcessHits(G4Step* step, G4TouchableHistory* /*history*/)
{
    // Gate: skip steps with no energy deposit
    G4double edep = step->GetTotalEnergyDeposit();
    if (edep == 0.) return false;

    // Create or accumulate hit
    auto hit = new MyHit();
    hit->SetEdep(edep);
    hit->SetPos(step->GetPostStepPoint()->GetPosition());
    fHitsCollection->insert(hit);
    return true;
}
```

The return value is **not used** by the Geant4 kernel (it is for user
dispatch between child SDs).

### EndOfEvent(G4HCofThisEvent* hce)

Called at the **end of each event**. Rarely needed; can be used for
late-created hit collections.

---

## G4SDManager

Singleton manager for all sensitive detectors.

### Registration (in ConstructSDandField)

```cpp
auto sd = new MySD("/myDet/mySD", "MyHitsCollection");
G4SDManager::GetSDMpointer()->AddNewDetector(sd);
SetSensitiveDetector("MyLogicalVolume", sd);
```

### Retrieving Collection IDs (in EventAction)

```cpp
G4int hcID = G4SDManager::GetSDMpointer()->GetCollectionID("MyHitsCollection");

// Or fully qualified: "SDname/collectionName"
G4int hcID = G4SDManager::GetSDMpointer()->GetCollectionID("mySD/MyHitsCollection");
```

Cache the ID (it doesn't change across events):

```cpp
if (fMyHCID == -1) {
    fMyHCID = G4SDManager::GetSDMpointer()->GetCollectionID("MyHitsCollection");
}
```

### Accessing Hits (in EventAction)

```cpp
void EventAction::EndOfEventAction(const G4Event* event)
{
    G4HCofThisEvent* hce = event->GetHCofThisEvent();
    if (!hce) return;

    auto collection = static_cast<MyHitsCollection*>(hce->GetHC(fMyHCID));
    for (std::size_t i = 0; i < collection->entries(); ++i) {
        auto hit = (*collection)[i];
        G4cout << "Hit " << i << ": edep=" << hit->GetEdep() << G4endl;
    }
}
```

### Activation / Inactivation (UI commands)

```
/hits/activate detector_name
/hits/inactivate detector_name
```

Category names work too: `/hits/inactivate myCal` disables all SDs
under `myCal`.

---

## G4MultiFunctionalDetector

Alternative to custom SD. Uses built-in `G4VPrimitiveScorer` classes
instead of custom hits. No custom `G4VHit` subclass needed.

```cpp
auto det = new G4MultiFunctionalDetector("crystal");
G4SDManager::GetSDMpointer()->AddNewDetector(det);

auto edepScorer = new G4PSEnergyDeposit("edep");       // Energy deposit
auto doseScorer = new G4PSDoseDeposit("dose");          // Dose per cell
auto trackScorer = new G4PSTrackLength("trackLength");  // Track length
auto fluxScorer = new G4PSCellFlux("flux");             // Cell flux

det->RegisterPrimitive(edepScorer);
det->RegisterPrimitive(doseScorer);

SetSensitiveDetector("CrystalLV", det);
```

Access results via `G4THitsMap`:

```cpp
G4int collID = G4SDManager::GetSDMpointer()->GetCollectionID("crystal/edep");
auto evtMap = static_cast<G4THitsMap<G4double>*>(hce->GetHC(collID));
for (auto& [copyNo, valuePtr] : *evtMap->GetMap()) {
    G4double edep = *valuePtr;
    // ...
}
```

### Built-in Primitive Scorers

| Scorer | Measures |
|--------|----------|
| `G4PSEnergyDeposit` | Sum of energy deposits |
| `G4PSDoseDeposit` | Dose (edep / cell mass) |
| `G4PSDoseDeposit3D` | Dose for 3D parameterised geometries |
| `G4PSTrackLength` | Sum of charged step lengths |
| `G4PSPassageTrackLength` | Track length (through-going only) |
| `G4PSCellFlux` | Track length / cell volume |
| `G4PSPassageCellFlux` | Passage cell flux |
| `G4PSFlatSurfaceCurrent` | Current at -Z surface |
| `G4PSFlatSurfaceFlux` | Flux at -Z surface |
| `G4PSSphereSurfaceCurrent` | Current at inner sphere surface |
| `G4PSPassageCurrent` | Current for through-going tracks |
| `G4PSMinKinEAtGeneration` | Minimum kinetic energy at creation |
| `G4PSNofSecondary` | Number of secondaries created |
| `G4PSNofStep` | Number of steps |
| `G4PSCellCharge` | Total charge of stopped particles |

### Filters

Restrict scoring to specific particles or energy ranges:

```cpp
auto gammaFilter = new G4SDParticleFilter("gammaFilter", "gamma");
auto eFilter = new G4SDKineticEnergyFilter("eFilter", 0.1*MeV, 10*MeV);

primitive->SetFilter(gammaFilter);
```

| Filter | Criteria |
|--------|----------|
| `G4SDChargedFilter` | Charged particles only |
| `G4SDNeutralFilter` | Neutral particles only |
| `G4SDParticleFilter` | Named particle(s) |
| `G4SDKineticEnergyFilter` | Energy range `[EKmin, EKmax)` |
| `G4SDParticleWithEnergyFilter` | Combined particle + energy filter |

---

## Two Ways to Attach SD to Volumes

```cpp
// By logical volume name (recommended):
SetSensitiveDetector("AbsoLV", sd);

// With recursive flag (attach to all volumes with this name):
SetSensitiveDetector("Chamber_LV", sd, true);

// By logical volume pointer (B5 style):
fHodoscope1Logical->SetSensitiveDetector(hodoscope1);
```

---

## Minimal Checklists

### Custom G4VHit subclass needs:
- [ ] `G4Allocator` with `operator new`/`operator delete`
- [ ] `G4ThreadLocal` allocator pointer
- [ ] `using HitsCollection = G4THitsCollection<MyHit>`
- [ ] `Draw()`, `Print()`, `operator==` overrides
- [ ] Data members + getters/setters

### Custom G4VSensitiveDetector subclass needs:
- [ ] Constructor calls `collectionName.insert(hitsCollectionName)`
- [ ] `Initialize()` creates collection, registers with `G4HCofThisEvent`
- [ ] `ProcessHits()` extracts data from `G4Step`, stores in hits

### DetectorConstruction needs:
- [ ] `ConstructSDandField()` method (implemented in addition to `Construct()`)
- [ ] SD instantiated + registered with `G4SDManager::AddNewDetector()`
- [ ] SD attached to logical volume via `SetSensitiveDetector()`

### EventAction needs (to consume hits):
- [ ] Cache collection ID via `G4SDManager::GetCollectionID()`
- [ ] Retrieve collection from `event->GetHCofThisEvent()->GetHC(id)`
- [ ] Iterate hits and process results
