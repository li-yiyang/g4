# Data Schema Recipes

Headers (run metadata) are written once. Body rows are written per event
(or per step/step-point, depending on schema).

---

## Simulation Header Metadata (All Recipes)

Written at the start of output in `RunAction::BeginOfRunAction`:

| Field | Type | Description |
|-------|------|-------------|
| `run_date` | string | ISO-8601 or ctime string |
| `random_seed` | int64 | From `CLHEP::HepRandom::getTheSeed()` or passed from `g4.cc` |
| `physics_list` | string | `G4RunManager::GetUserPhysicsList()->GetName()` |
| `detector_name` | string | User-defined label |
| `n_events` | int | Total number of primary events |
| `primary_particle` | string | From `G4ParticleGun` or GPS config |
| `primary_energy` | double | Nominal beam energy |
| `primary_energy_unit` | string | "MeV", "GeV", etc. |
| `world_material` | string | E.g. "G4_AIR", "G4_Galactic" |

---

## Recipe A — Counter Detector

**Use when:** Per-event scalar readout (energy deposit, photon count,
ADC value) from one or more detector volumes. Minimal output—one row per
event per detector, or one row per event if aggregated.

### Schema

| Column | Type | Required | Description |
|--------|------|----------|-------------|
| `event_id` | int | Yes | Event number (0-based or 1-based) |
| `detector_id` | int/string | No | Distinguish multiple detectors; omit if single |
| `time` | double | No | Hit time (ns); omit if not needed |
| `value` | double | Yes | `edep` (MeV), `photon_cnt`, or `adc_value` |
| `value_type` | string | No | `"edep"`, `"photons"`, `"adc"` — useful if schema is shared |
| `particle` | string | Yes | Input particle type from particle gun |
| `track_id` | int | No | Track ID of the depositing particle |
| `volume_name` | string | No | Which detector volume recorded the hit |

### Data Source

**Per-step accumulation (SteppingAction):**

```cpp
void SteppingAction::UserSteppingAction(const G4Step* step) {
    G4double edep = step->GetTotalEnergyDeposit();
    if (edep <= 0.) return;
    G4String vol = step->GetPreStepPoint()->GetPhysicalVolume()->GetName();
    if (vol == "Target") fEdepTarget += edep;
    if (vol == "Scintillator") {
        fPhotonCnt += edep;  // simplified: edep as proxy for photons
    }
}
```

**Per-event finalization (EventAction):**

```cpp
void EventAction::EndOfEventAction(const G4Event* event) {
    auto* primary = event->GetPrimaryVertex()->GetPrimary();
    G4String particle = primary->GetParticleDefinition()->GetParticleName();
    fOutput << event->GetEventID() << ","
            << fEdepTarget / MeV << ","
            << particle << std::endl;
}
```

### CSV Output Example

```csv
event_id,detector_id,time_ns,edep_MeV,particle
0,target,0.342,4.52,gamma
1,target,0.287,6.01,gamma
2,scint,1.204,0.89,e-
```

### G4AnalysisManager Ntuple Setup

```cpp
auto* am = G4AnalysisManager::Instance();
am->CreateNtuple("hits", "Detector hits");
am->CreateNtupleIColumn("event_id");
am->CreateNtupleSColumn("detector_id");
am->CreateNtupleDColumn("time_ns");
am->CreateNtupleDColumn("edep_MeV");
am->CreateNtupleSColumn("particle");
am->FinishNtuple();
```

---

## Recipe B — Waveform Recorder

**Use when:** Recording time-indexed ADC samples per event, simulating a
digitizer or waveform digitizer.

### Schema

**Per-event header:**

| Column | Type | Description |
|--------|------|-------------|
| `event_id` | int | Event number |
| `trigger_time` | double | Trigger time (ns) |
| `n_samples` | int | Number of samples in this event |
| `sample_interval` | double | Time between samples (ns) |
| `particle` | string | Input particle type |

**Per-sample body (repeated `n_samples` times per event):**

| Column | Type | Description |
|--------|------|-------------|
| `event_id` | int | Event number (for flat-table storage) |
| `sample_index` | int | Sample index (0..n_samples-1) |
| `time` | double | Absolute time of sample (ns) |
| `adc_value` | double/int | Digitized amplitude |

### Implementation Pattern

```cpp
// In SteppingAction or SensitiveDetector::ProcessHits
// Accumulate per-step energy deposits into a time-binned vector
std::vector<double>& waveform = fWaveforms[event_id];
G4double global_time = step->GetPreStepPoint()->GetGlobalTime();
G4int idx = (G4int)(global_time / fSampleInterval);
if (idx >= 0 && idx < fNumSamples) {
    waveform[idx] += step->GetTotalEnergyDeposit();
}
```

### CSV Output Example

```csv
event_id,trigger_time_ns,n_samples,sample_interval_ns,particle
0,0.0,100,0.1,gamma
event_id,sample_idx,time_ns,adc
0,0,0.0,0
0,1,0.1,0
0,2,0.2,3.2
0,3,0.3,12.5
...
```

For a DuckDB or binary format, the per-event header and per-sample body
may be stored in separate tables, joined by `event_id`.

---

## Recipe C — Verbose Debug Logger

**Use when:** Recording comprehensive step-by-step tracking information for
debugging and validation. One row per tracked step. High data volume.

### Schema

| Column | Type | Origin | Description |
|--------|------|--------|-------------|
| `event_id` | int | `G4Event` | Event number |
| `track_id` | int | `G4Track` | Track identifier |
| `step_number` | int | `G4Step` | Step index for this track |
| `pdg` | int | `G4ParticleDefinition` | PDG encoding |
| `parent_pdg` | int | Parent track | PDG encoding of parent (0 for primary) |
| `parent_track_id` | int | `G4Track` | Track ID of parent |
| `particle_name` | string | `G4ParticleDefinition` | Human-readable particle name |
| `charge` | double | `G4ParticleDefinition` | Charge in e+ units |
| `kinetic_energy` | double | `G4Track` | Current kinetic energy (MeV) |
| `momentum_mag` | double | `G4Track` | Magnitude of momentum (MeV/c) |
| `px`, `py`, `pz` | double | `G4Track` | Momentum components (MeV/c) |
| `x`, `y`, `z` | double | `StepPoint` | Position in world coordinates (mm) |
| `time` | double | `StepPoint` | Global time (ns) |
| `time_from_event` | double | `StepPoint` | Global time since event start (ns) |
| `step_length` | double | `G4Step` | Geometrical step length (mm) |
| `track_length` | double | `StepPoint` | Total track length so far (mm) |
| `energy_deposited` | double | `G4Step` | Energy deposited in this step (MeV) |
| `proc_id` | int | `G4VProcess` | `process_type * 100 + process_sub_type` |
| `proc_name` | string | `G4VProcess` | Process that defined the step |
| `volume_name` | string | `G4VPhysicalVolume` | Physical volume name |
| `volume_copy` | int | `G4TouchableHistory` | Copy number of current volume |
| `status` | int | `G4Track` | Track status code |

### Step-Level Implementation

```cpp
void SteppingAction::UserSteppingAction(const G4Step* step) {
    auto* track = step->GetTrack();
    auto* pre = step->GetPreStepPoint();
    auto* post = step->GetPostStepPoint();
    auto* particle = track->GetParticleDefinition();
    auto* touchable = (G4TouchableHistory*)(pre->GetTouchable());

    G4int proc_type = 0, proc_subtype = 0;
    G4String proc_name = "none";
    if (auto* proc = post->GetProcessDefinedStep()) {
        proc_type = proc->GetProcessType();
        proc_subtype = proc->GetProcessSubType();
        proc_name = proc->GetProcessName();
    }

    G4String parent_name = "primary";
    G4int parent_pdg = 0;
    G4int parent_track_id = 0;
    if (track->GetParentID() > 0) {
        // Parent info not directly available from G4Track;
        // store track_id -> pdg mapping in TrackingAction
        parent_pdg = fTrackPDGMap[track->GetParentID()];
        parent_track_id = track->GetParentID();
    }

    G4ThreeVector pos = pre->GetPosition();
    G4ThreeVector mom = pre->GetMomentum();

    // Write row via ofstream, DuckDB INSERT, or G4AnalysisManager ntuple
    fDebugFile
        << fCurrentEventID << ","
        << track->GetTrackID() << ","
        << track->GetCurrentStepNumber() << ","
        << particle->GetPDGEncoding() << ","
        << parent_pdg << ","
        << parent_track_id << ","
        << particle->GetParticleName() << ","
        << particle->GetPDGCharge() << ","
        << pre->GetKineticEnergy() / MeV << ","
        << mom.mag() / MeV << ","
        << mom.x() / MeV << "," << mom.y() / MeV << "," << mom.z() / MeV << ","
        << pos.x() / mm << "," << pos.y() / mm << "," << pos.z() / mm << ","
        << pre->GetGlobalTime() / ns << ","
        << (pre->GetGlobalTime() - fEventStartTime) / ns << ","
        << step->GetStepLength() / mm << ","
        << track->GetTrackLength() / mm << ","
        << step->GetTotalEnergyDeposit() / MeV << ","
        << proc_type * 100 + proc_subtype << ","
        << proc_name << ","
        << touchable->GetVolume()->GetName() << ","
        << touchable->GetCopyNumber() << ","
        << track->GetTrackStatus()
        << std::endl;
}
```

### Tracking-Action Sidecar (for parent tracking)

```cpp
void TrackingAction::PreUserTrackingAction(const G4Track* track) {
    fTrackPDGMap[track->GetTrackID()] =
        track->GetParticleDefinition()->GetPDGEncoding();
}
```

### G4AnalysisManager Ntuple Setup (Verbose Logger)

```cpp
auto* am = G4AnalysisManager::Instance();
am->CreateNtuple("debug", "Step-by-step tracking debug");
am->CreateNtupleIColumn("event_id");
am->CreateNtupleIColumn("track_id");
am->CreateNtupleIColumn("step_number");
am->CreateNtupleIColumn("pdg");
am->CreateNtupleIColumn("parent_pdg");
am->CreateNtupleIColumn("parent_track_id");
am->CreateNtupleSColumn("particle_name");
am->CreateNtupleDColumn("charge");
am->CreateNtupleDColumn("kinetic_energy_MeV");
am->CreateNtupleDColumn("momentum_MeVc");
am->CreateNtupleDColumn("px_MeVc");
am->CreateNtupleDColumn("py_MeVc");
am->CreateNtupleDColumn("pz_MeVc");
am->CreateNtupleDColumn("x_mm");
am->CreateNtupleDColumn("y_mm");
am->CreateNtupleDColumn("z_mm");
am->CreateNtupleDColumn("time_ns");
am->CreateNtupleDColumn("time_from_event_ns");
am->CreateNtupleDColumn("step_length_mm");
am->CreateNtupleDColumn("track_length_mm");
am->CreateNtupleDColumn("energy_deposited_MeV");
am->CreateNtupleIColumn("process_id");
am->CreateNtupleSColumn("process_name");
am->CreateNtupleSColumn("volume_name");
am->CreateNtupleIColumn("volume_copy");
am->CreateNtupleIColumn("status");
am->FinishNtuple();
```
