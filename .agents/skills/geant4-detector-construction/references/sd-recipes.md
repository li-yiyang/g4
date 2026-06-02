# Sensitive Detector Recipes — Patterns from Geant4 Examples

Patterns extracted from Geant4 11.4 official examples under
`/Users/ryo/Sources/geant4-11.4.1/examples/`. Choose the pattern
that matches your detector type.

---

## Decision Flowchart

```
What kind of detector?
├─ Simple accumulator (total edep per volume, no per-hit detail)
│   → Pattern A: UserSteppingAction (B4a)
├─ Calorimeter (many identical cells, accumulate energy per cell)
│   → Pattern B: Pre-allocated Accumulated Hits (B4c)
├─ Tracker / wire chamber (per-step position + time)
│   → Pattern C: Per-Step Created Hits (B2a/B2b)
├─ Scintillator / hodoscope (earliest time per element)
│   → Pattern D: One-Hit-Per-Element (B5 Hodoscope)
├─ Scoring mesh (dose, flux, no custom code needed)
│   → Pattern E: G4MultiFunctionalDetector (B3a/B3b)
├─ Multiple different detector types
│   → Pattern F: Multi-detector with different SDs (B5)
```

---

## Pattern A: UserSteppingAction (No SD/Hit)

**Used by:** B4a, AnaEx01
**Best for:** Simple energy deposit / track length accumulation without
per-hit detail.

**How it works:** `G4UserSteppingAction` checks which volume the step
is in, and directly accumulates data into `EventAction` member variables.

### SteppingAction

```cpp
void SteppingAction::UserSteppingAction(const G4Step* step)
{
    auto volume = step->GetPreStepPoint()->GetTouchableHandle()->GetVolume();
    auto edep = step->GetTotalEnergyDeposit();

    if (volume == fDetConstruction->GetAbsorberPV()) {
        fEventAction->AddAbs(edep);
    }
    if (volume == fDetConstruction->GetGapPV()) {
        fEventAction->AddGap(edep);
    }
}
```

### EventAction

```cpp
void EventAction::EndOfEventAction(const G4Event* event)
{
    // fEnergyAbs accumulated across all steps in this event
    analysisManager->FillH1(0, fEnergyAbs);
    analysisManager->AddNtupleRow();
}
```

### Requirements
- Physical volume pointers accessible from `DetectorConstruction` via getters.
- No `ConstructSDandField()` needed for SD.
- No Hit classes, no SD classes.

**Pros:** Zero boilerplate. Simple.
**Cons:** No per-hit storage. Cannot implement digitization.

---

## Pattern B: Pre-allocated Accumulated Hits (Calorimeter)

**Used by:** B4c (`CalorimeterSD` + `CalorHit`), B5 (`EmCalorimeterSD` + `EmCalorimeterHit`)
**Best for:** Calorimeters with many identical cells, where you want per-cell
accumulated energy deposited over all steps.

**Key idea:** All hits for all cells are created once in `Initialize()`,
then `ProcessHits()` accesses by cell index and **accumulates** data.

### CalorHit (B4c style)

```cpp
// CalorHit.hh
class CalorHit : public G4VHit
{
public:
    void Add(G4double de, G4double dl) { fEdep += de; fTrackLength += dl; }
    G4double GetEdep() const { return fEdep; }
    G4double GetTrackLength() const { return fTrackLength; }

    inline void* operator new(size_t);
    inline void  operator delete(void*);
    void Draw() override {}
    void Print() override;

private:
    G4double fEdep = 0.;
    G4double fTrackLength = 0.;
};

using CalorHitsCollection = G4THitsCollection<CalorHit>;
extern G4ThreadLocal G4Allocator<CalorHit>* CalorHitAllocator;
```

### CalorimeterSD (B4c style)

```cpp
void CalorimeterSD::Initialize(G4HCofThisEvent* hce)
{
    fHitsCollection = new CalorHitsCollection(SensitiveDetectorName, collectionName[0]);
    auto hcID = G4SDManager::GetSDMpointer()->GetCollectionID(collectionName[0]);
    hce->AddHitsCollection(hcID, fHitsCollection);

    // Pre-allocate: one hit per cell + one "total" hit
    for (G4int i = 0; i < fNofCells + 1; i++) {
        fHitsCollection->insert(new CalorHit());
    }
}

G4bool CalorimeterSD::ProcessHits(G4Step* step, G4TouchableHistory*)
{
    auto edep = step->GetTotalEnergyDeposit();
    G4double stepLength = 0.;
    if (step->GetTrack()->GetDefinition()->GetPDGCharge() != 0.) {
        stepLength = step->GetStepLength();
    }
    if (edep == 0. && stepLength == 0.) return false;

    auto layerNumber = step->GetPreStepPoint()->GetTouchable()->GetReplicaNumber(1);

    (*fHitsCollection)[layerNumber]->Add(edep, stepLength);               // per-cell
    (*fHitsCollection)[fHitsCollection->entries() - 1]->Add(edep, stepLength); // total
    return true;
}
```

### Attaching SD (in DetectorConstruction)

```cpp
void DetectorConstruction::ConstructSDandField()
{
    auto absoSD = new CalorimeterSD("AbsorberSD", "AbsorberHitsCollection", fNofLayers);
    G4SDManager::GetSDMpointer()->AddNewDetector(absoSD);
    SetSensitiveDetector("AbsoLV", absoSD);
}
```

### Consuming Hits (in EventAction)

```cpp
void EventAction::EndOfEventAction(const G4Event* event)
{
    auto hcID = G4SDManager::GetSDMpointer()->GetCollectionID("AbsorberHitsCollection");
    auto hce = event->GetHCofThisEvent();
    auto collection = static_cast<CalorHitsCollection*>(hce->GetHC(hcID));

    auto totalHit = (*collection)[collection->entries() - 1];
    analysisManager->FillH1(0, totalHit->GetEdep());
}
```

**Pros:** Memory efficient (fixed number of hits). Good for segmented detectors.
**Cons:** Must know number of cells in advance.

---

## Pattern C: Per-Step Created Hits (Tracker)

**Used by:** B2a/B2b (`TrackerSD` + `TrackerHit`), B5 (`DriftChamberSD` + `DriftChamberHit`)
**Best for:** Trackers, wire chambers, silicon strips — where each
step creates a separate measurable hit with position and time.

**Key idea:** Each step in the sensitive volume creates a **new** hit object.

### TrackerHit (B2 style)

```cpp
class TrackerHit : public G4VHit
{
public:
    void SetTrackID(G4int track)    { fTrackID = track; }
    void SetChamberNb(G4int chamb)  { fChamberNb = chamb; }
    void SetEdep(G4double de)       { fEdep = de; }
    void SetPos(G4ThreeVector xyz)  { fPos = xyz; }
    // ... getters ...

    inline void* operator new(size_t);
    inline void  operator delete(void*);
    void Draw() override;   // Draws a red circle at hit position
    void Print() override;

private:
    G4int         fTrackID = -1;
    G4int         fChamberNb = -1;
    G4double      fEdep = 0.;
    G4ThreeVector fPos;
};

using TrackerHitsCollection = G4THitsCollection<TrackerHit>;
extern G4ThreadLocal G4Allocator<TrackerHit>* TrackerHitAllocator;
```

### TrackerSD (B2 style)

```cpp
void TrackerSD::Initialize(G4HCofThisEvent* hce)
{
    fHitsCollection = new TrackerHitsCollection(SensitiveDetectorName, collectionName[0]);
    G4int hcID = G4SDManager::GetSDMpointer()->GetCollectionID(collectionName[0]);
    hce->AddHitsCollection(hcID, fHitsCollection);
    // No pre-allocation — hits created on demand
}

G4bool TrackerSD::ProcessHits(G4Step* step, G4TouchableHistory*)
{
    G4double edep = step->GetTotalEnergyDeposit();
    if (edep == 0.) return false;

    auto newHit = new TrackerHit();
    newHit->SetTrackID(step->GetTrack()->GetTrackID());
    newHit->SetChamberNb(step->GetPreStepPoint()->GetTouchableHandle()->GetCopyNumber());
    newHit->SetEdep(edep);
    newHit->SetPos(step->GetPostStepPoint()->GetPosition());
    fHitsCollection->insert(newHit);
    return true;
}
```

### B5 DriftChamberSD variant (adds local position + time)

```cpp
G4bool DriftChamberSD::ProcessHits(G4Step* step, G4TouchableHistory*)
{
    auto charge = step->GetTrack()->GetDefinition()->GetPDGCharge();
    if (charge == 0.) return true;  // Only charged particles

    auto touchable = step->GetPreStepPoint()->GetTouchableHandle();
    auto copyNo = touchable->GetVolume(1)->GetCopyNo();  // Layer number via mother

    auto hit = new DriftChamberHit(copyNo);
    hit->SetWorldPos(step->GetPreStepPoint()->GetPosition());
    hit->SetLocalPos(touchable->GetHistory()->GetTopTransform()
                     .TransformPoint(step->GetPreStepPoint()->GetPosition()));
    hit->SetTime(step->GetPreStepPoint()->GetGlobalTime());
    fHitsCollection->insert(hit);
    return true;
}
```

### Attaching SD (with recursion for replicas)

```cpp
void DetectorConstruction::ConstructSDandField()
{
    auto trackerSD = new TrackerSD("/TrackerChamberSD", "TrackerHitsCollection");
    G4SDManager::GetSDMpointer()->AddNewDetector(trackerSD);
    SetSensitiveDetector("Chamber_LV", trackerSD, true);  // true = recursive
}
```

**Pros:** Flexible — any number of hits per event. Full per-step data preserved.
**Cons:** More memory per event.

---

## Pattern D: One-Hit-Per-Element with Earliest-Time (Hodoscope)

**Used by:** B5 (`HodoscopeSD` + `HodoscopeHit`)
**Best for:** Scintillators, hodoscopes, or trigger counters where
you want the earliest hit time per sensor element.

**Key idea:** If an element already has a hit, keep the earlier time.
Only create a new hit for previously untouched elements.

```cpp
G4bool HodoscopeSD::ProcessHits(G4Step* step, G4TouchableHistory*)
{
    auto edep = step->GetTotalEnergyDeposit();
    if (edep == 0.) return true;

    auto copyNo = step->GetPreStepPoint()->GetTouchableHandle()->GetCopyNumber();
    auto hitTime = step->GetPreStepPoint()->GetGlobalTime();

    // Check if this element already has a hit
    for (std::size_t i = 0; i < fHitsCollection->entries(); ++i) {
        if ((*fHitsCollection)[i]->GetID() == copyNo) {
            if ((*fHitsCollection)[i]->GetTime() > hitTime) {
                (*fHitsCollection)[i]->SetTime(hitTime);  // Update to earlier time
            }
            return true;
        }
    }

    // New element: create a hit
    auto hit = new HodoscopeHit(copyNo, hitTime);
    fHitsCollection->insert(hit);
    return true;
}
```

**Pros:** Compact — at most one hit per element per event.
**Cons:** Requires linear search through hits collection.

---

## Pattern E: G4MultiFunctionalDetector (No Custom Code)

**Used by:** B3a/B3b
**Best for:** Dose mapping, simple energy scoring, flux calculations —
when you only need built-in quantities and don't need per-hit
storage for digitization.

```cpp
void DetectorConstruction::ConstructSDandField()
{
    auto cryst = new G4MultiFunctionalDetector("crystal");
    G4SDManager::GetSDMpointer()->AddNewDetector(cryst);

    auto edepScorer = new G4PSEnergyDeposit("edep");
    cryst->RegisterPrimitive(edepScorer);

    SetSensitiveDetector("CrystalLV", cryst);

    // For dose in patient volume
    auto patient = new G4MultiFunctionalDetector("patient");
    G4SDManager::GetSDMpointer()->AddNewDetector(patient);

    auto doseScorer = new G4PSDoseDeposit("dose");
    patient->RegisterPrimitive(doseScorer);

    SetSensitiveDetector("PatientLV", patient);
}
```

Access results (in EventAction or RunAction):

```cpp
void EventAction::EndOfEventAction(const G4Event* event)
{
    auto hcID = G4SDManager::GetSDMpointer()->GetCollectionID("crystal/edep");
    auto hce = event->GetHCofThisEvent();
    if (!hce) return;

    auto evtMap = static_cast<G4THitsMap<G4double>*>(hce->GetHC(hcID));
    for (auto& [copyNo, valuePtr] : *evtMap->GetMap()) {
        G4double edep = *valuePtr;
        // copyNo = crystal number, edep = total energy in that crystal
    }
}
```

**Pros:** Zero custom code. Many built-in scorers. Filters available.
**Cons:** Limited to built-in quantities. No per-event hit detail for digitization.

---

## Pattern F: Multi-Detector (Multiple SD Types)

**Used by:** B5 (6 SDs: 2x Hodoscope, 2x DriftChamber, 1x EmCal, 1x HadCal)
**Best for:** Complex experiments with different detector subsystems.

**Key practices from B5:**

### Each SD has its own name and collection

```cpp
void DetectorConstruction::ConstructSDandField()
{
    auto sdManager = G4SDManager::GetSDMpointer();

    auto hodoscope1 = new HodoscopeSD("/hodoscope1");
    sdManager->AddNewDetector(hodoscope1);
    fHodoscope1Logical->SetSensitiveDetector(hodoscope1);

    auto chamber1 = new DriftChamberSD("/chamber1");
    sdManager->AddNewDetector(chamber1);
    fWirePlane1Logical->SetSensitiveDetector(chamber1);

    auto emCal = new EmCalorimeterSD("/EMcalorimeter");
    sdManager->AddNewDetector(emCal);
    fCellLogical->SetSensitiveDetector(emCal);
    // ...
}
```

### Cache collection IDs in EventAction::BeginOfEventAction

```cpp
void EventAction::BeginOfEventAction(const G4Event*)
{
    if (fHodHCID[0] == -1) {  // First-run initialization
        auto sdManager = G4SDManager::GetSDMpointer();
        fHodHCID[0] = sdManager->GetCollectionID("hodoscope1/hodoscopeColl");
        fHodHCID[1] = sdManager->GetCollectionID("hodoscope2/hodoscopeColl");
        fDriftHCID[0] = sdManager->GetCollectionID("chamber1/driftChamberColl");
        fDriftHCID[1] = sdManager->GetCollectionID("chamber2/driftChamberColl");
        fCalHCID[0]   = sdManager->GetCollectionID("EMcalorimeter/EMcalorimeterColl");
        fCalHCID[1]   = sdManager->GetCollectionID("HadCalorimeter/HadCalorimeterColl");
    }
}
```

Note: Fully qualified name = `"<SDname>/<collectionName>"`. B5 SD names
start with `/` (e.g., `/hodoscope1`), so the qualified form is
`"hodoscope1/hodoscopeColl"`.

### Process each detector type differently

```cpp
void EventAction::EndOfEventAction(const G4Event* event)
{
    auto hce = event->GetHCofThisEvent();
    if (!hce) return;

    for (G4int iDet = 0; iDet < kDim; ++iDet) {
        // Drift chamber: per-step hits with track information
        auto driftHC = static_cast<DriftChamberHitsCollection*>(
            hce->GetHC(fDriftHCID[iDet]));
        for (std::size_t i = 0; i < driftHC->entries(); ++i) {
            auto hit = static_cast<DriftChamberHit*>(driftHC->GetHit(i));
            // Process per-step hit...
        }
    }
    // ... calorimeters, hodoscopes ...
}
```

**Pros:** Complete flexibility. Each subsystem gets tailored SD logic.
**Cons:** Most code. Multiple classes to maintain.

---

## Quick Reference: Which Pattern When

| Detector Type | Pattern | Example | Key Feature |
|--------------|---------|---------|-------------|
| Simple counter | A (SteppingAction) | B4a | No SD code needed |
| Segmented calorimeter | B (Pre-allocated) | B4c | Fixed cell count, accumulate |
| Tracker / wire chamber | C (Per-step) | B2a/B2b | Per-step position + time |
| Scintillator / hodoscope | D (One-hit-per-element) | B5 Hodoscope | Earliest time semantics |
| Dose / flux scoring | E (MultiFunctionalDetector) | B3a/B3b | Zero custom code |
| Multi-subsystem experiment | F (Multi-detector) | B5 | Multiple SD types |
