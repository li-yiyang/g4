# Geant4 User Action Hooks — Data Access Reference

## Hook Lifecycle

```
RunAction::BeginOfRunAction()
  └─ for each event:
       EventAction::BeginOfEventAction()
         └─ for each primary track:
              TrackingAction::PreUserTrackingAction()
                └─ for each step:
                     SteppingAction::UserSteppingAction()
                └─ TrackingAction::PostUserTrackingAction()
       EventAction::EndOfEventAction()
  └─ RunAction::EndOfRunAction()
```

## G4UserRunAction

```cpp
#include <G4UserRunAction.hh>
class RunAction : public G4UserRunAction {
public:
    void BeginOfRunAction(const G4Run*) override;
    void EndOfRunAction(const G4Run*) override;
};
```

**Purpose:** Open/close output files. Print run-level statistics aggregated from
`G4Accumulable` or a custom `Run` subclass.

**File lifecycle pattern:**

```cpp
void RunAction::BeginOfRunAction(const G4Run*) {
    auto* am = G4AnalysisManager::Instance();
    am->OpenFile("output.root");  // or .csv, .hdf5, .xml
}

void RunAction::EndOfRunAction(const G4Run*) {
    auto* am = G4AnalysisManager::Instance();
    am->Write();
    am->CloseFile();
}
```

For plain `std::ofstream`, open in `BeginOfRunAction`, close in
`EndOfRunAction`. For DuckDB, open the database in `BeginOfRunAction` and close
in `EndOfRunAction`.

---

## G4UserEventAction

```cpp
#include <G4UserEventAction.hh>
class EventAction : public G4UserEventAction {
public:
    void BeginOfEventAction(const G4Event*) override;
    void EndOfEventAction(const G4Event*) override;
};
```

**Purpose:** Reset per-event accumulators in `BeginOfEventAction`. Finalize and
write data in `EndOfEventAction`. Access hit collections.

**Accessing hits from sensitive detectors:**

```cpp
void EventAction::EndOfEventAction(const G4Event* event) {
    G4HCofThisEvent* hce = event->GetHCofThisEvent();
    if (!hce) return;

    G4SDManager* sdm = G4SDManager::GetSDMpointer();
    G4int coll_id = sdm->GetCollectionID("myDetector/edep");

    G4THitsMap<G4double>* evt_map =
        static_cast<G4THitsMap<G4double>*>(hce->GetHC(coll_id));

    for (auto& [copy_nb, val_ptr] : *evt_map->GetMap()) {
        G4double edep = *val_ptr;
        // Fill ntuple, write to file, etc.
    }
}
```

**Accessing event-level info:**

```cpp
const G4PrimaryVertex* vertex = event->GetPrimaryVertex();
G4ThreeVector pos = vertex->GetPosition();
G4PrimaryParticle* primary = vertex->GetPrimary();
G4String particle_name = primary->GetParticleDefinition()->GetParticleName();
G4double kinetic_energy = primary->GetKineticEnergy();
G4int event_id = event->GetEventID();
```

**Filling ntuples (G4AnalysisManager):**

```cpp
void EventAction::EndOfEventAction(const G4Event*) {
    auto* am = G4AnalysisManager::Instance();
    am->FillNtupleDColumn(0, fEdep);
    am->AddNtupleRow();
}
```

**Writing CSV via ofstream:**

```cpp
void EventAction::EndOfEventAction(const G4Event* event) {
    // fCsvFile is a std::ofstream&, opened in RunAction::BeginOfRunAction
    fCsvFile << event->GetEventID() << ","
             << fEdep / MeV << ","
             << G4RunManager::GetRunManager()->GetCurrentEvent()
                    ->GetPrimaryVertex()->GetPrimary()
                    ->GetParticleDefinition()->GetParticleName()
             << std::endl;
}
```

---

## G4UserTrackingAction

```cpp
#include <G4UserTrackingAction.hh>
class TrackingAction : public G4UserTrackingAction {
public:
    void PreUserTrackingAction(const G4Track*) override;
    void PostUserTrackingAction(const G4Track*) override;
};
```

**Purpose:** Per-track hooks. `PreUserTrackingAction` fires when the track is
created; `PostUserTrackingAction` fires when the track terminates.

**Available data from `G4Track`:**

| Method | Returns | Description |
|--------|---------|-------------|
| `GetTrackID()` | `G4int` | Unique track ID in event |
| `GetParentID()` | `G4int` | Parent track ID (0 for primary) |
| `GetParticleDefinition()->GetParticleName()` | `G4String` | Particle name |
| `GetParticleDefinition()->GetPDGEncoding()` | `G4int` | PDG code |
| `GetParticleDefinition()->GetPDGCharge()` | `G4double` | Charge (e+ units) |
| `GetKineticEnergy()` | `G4double` | Kinetic energy |
| `GetMomentumDirection()` | `G4ThreeVector` | Unit momentum vector |
| `GetPosition()` | `G4ThreeVector` | Current position |
| `GetGlobalTime()` | `G4double` | Time since event start |
| `GetVertexPosition()` | `G4ThreeVector` | Track creation position |
| `GetVertexKineticEnergy()` | `G4double` | Initial kinetic energy |
| `GetCreatorProcess()` | `const G4VProcess*` | Process that created this track |
| `GetVolume()` | `G4VPhysicalVolume*` | Current physical volume |
| `GetTrackStatus()` | `G4TrackStatus` | Active, stopped, killed, etc. |

**Example — capture secondary creation in PreUserTrackingAction:**

```cpp
void TrackingAction::PreUserTrackingAction(const G4Track* track) {
    if (track->GetParentID() == 0) return;  // skip primaries
    auto* am = G4AnalysisManager::Instance();
    // Fill histogram of secondary kinetic energy spectrum
    am->FillH1(0, track->GetKineticEnergy());
}
```

---

## G4UserSteppingAction

```cpp
#include <G4UserSteppingAction.hh>
class SteppingAction : public G4UserSteppingAction {
public:
    void UserSteppingAction(const G4Step*) override;
};
```

**Purpose:** Fired at the end of every step. Most granular data access.
**⚠ Do NOT modify `G4Track` here** (only `TrackStatus` is allowed).

**Available data from `G4Step`:**

| Method | Returns | Description |
|--------|---------|-------------|
| `GetTrack()` | `G4Track*` | Current track |
| `GetPreStepPoint()` | `G4StepPoint*` | State before step |
| `GetPostStepPoint()` | `G4StepPoint*` | State after step |
| `GetTotalEnergyDeposit()` | `G4double` | Energy deposited in this step |
| `GetNonIonizingEnergyDeposit()` | `G4double` | Non-ionizing energy deposit |
| `GetStepLength()` | `G4double` | Geometrical step length |
| `GetDeltaEnergy()` | `G4double` | Energy change in step |
| `GetDeltaPosition()` | `G4ThreeVector` | Position displacement |
| `GetNumberOfSecondariesInStep()` | `G4int` | Secondaries created this step |

**Available from `G4StepPoint` (PreStepPoint / PostStepPoint):**

| Method | Returns | Description |
|--------|---------|-------------|
| `GetPosition()` | `G4ThreeVector` | World coordinates |
| `GetGlobalTime()` | `G4double` | Global time |
| `GetLocalTime()` | `G4double` | Time since track creation |
| `GetKineticEnergy()` | `G4double` | Kinetic energy |
| `GetMomentum()` | `G4ThreeVector` | Momentum vector |
| `GetMomentumDirection()` | `G4ThreeVector` | Unit momentum vector |
| `GetMomentum()` | `G4ThreeVector` | Momentum vector (mag * direction) |
| `GetPhysicalVolume()` | `G4VPhysicalVolume*` | Physical volume |
| `GetTouchable()` | `G4TouchableHistory*` | Touchable (for copy number etc.) |
| `GetSafety()` | `G4double` | Distance to next boundary |
| `GetProcessDefinedStep()` | `const G4VProcess*` | Process that limited the step |
| `GetTotalTrackLength()` | `G4double` | Length of track up to this point |
| `GetVelocity()` | `G4double` | Velocity (units of c) |
| `GetBeta()` | `G4double` | Beta |
| `GetGamma()` | `G4double` | Gamma factor |

**Accessing copy number from touchable:**

```cpp
G4TouchableHistory* touchable =
    (G4TouchableHistory*)(step->GetPreStepPoint()->GetTouchable());
G4int copy_no = touchable->GetCopyNumber();
G4int copy_no_mother = touchable->GetCopyNumber(1);  // one level up
G4String vol_name = touchable->GetVolume()->GetName();
```

**Process identification (for verbose logger recipe):**

```cpp
const G4VProcess* process = step->GetPostStepPoint()->GetProcessDefinedStep();
G4int proc_type = process->GetProcessType();          // 0..6
G4int proc_subtype = process->GetProcessSubType();     // 0..*
G4int proc_id = proc_type * 100 + proc_subtype;
G4String proc_name = process->GetProcessName();
```

Process types: 0=NotDefined, 1=Transportation, 2=Electromagnetic,
3=Optical, 4=Hadronic, 5=PhotoleptonHadron, 6=Decay, 7=General, 8=Parameterisation

---

## G4UserStackingAction

```cpp
#include <G4UserStackingAction.hh>
class StackingAction : public G4UserStackingAction {
public:
    G4ClassificationOfNewTrack ClassifyNewTrack(const G4Track*) override;
    void NewStage() override;
    void PrepareNewEvent() override;
};
```

**Purpose:** Filter which secondaries get tracked. Return `fUrgent` (track),
`fWaiting` (postpone), `fKill` (discard). Used for aborting low-energy or
uninteresting secondaries to reduce data volume.

---

## Multi-Threading Considerations

- `G4UserRunAction` methods are called on the **master thread** only.
- `BeginOfRunAction/EndOfRunAction`: master thread for file I/O. Use worker
  run actions for merging.
- `G4AnalysisManager` is thread-safe for ROOT output; `SetNtupleMerging(true)`
  merges ntuples from workers.
- For CSV ofstream: use `G4Threading::G4GetThreadId()` in filename to avoid
  collisions, or write only from master.
- `G4AccumulableManager::Merge()` handles thread-safe value merging.

## Header Metadata (Run-Level Info)

For including simulation metadata in output:
```cpp
// In RunAction::BeginOfRunAction
G4int seed = G4RunManager::GetRunManager()->GetRandomNumberStore()
                 ? G4RunManager::GetRunManager()->GetRandomNumberStoreDir()[0]
                 : -1;
G4String phys_list = G4RunManager::GetRunManager()
                         ->GetUserPhysicsList()->GetName();
G4String date = G4RunManager::GetRunManager()->GetRunIDCounter()...;
```
