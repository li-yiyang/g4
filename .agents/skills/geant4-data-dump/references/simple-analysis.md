# Simple In-Simulation Analysis Recipes

Perform these analyses during the simulation to reduce data volume and
eliminate post-processing steps. All computations happen in Geant4
UserActions before data is written to the output file.

---

## Recipe 1: Counter Accumulator

**Use when:** Counting-detector mode — accumulate hit energy per detector
volume per event into scalar values.

**What it produces:** Per-event `edep` per volume (like an ADC readout)

### SteppingAction

```cpp
void SteppingAction::UserSteppingAction(const G4Step* step) {
    G4double edep = step->GetTotalEnergyDeposit();
    if (edep <= 0.) return;

    G4String vol_name =
        step->GetPreStepPoint()->GetPhysicalVolume()->GetName();

    if (vol_name == "DetectorA") {
        fEdepDetA += edep;
    } else if (vol_name == "DetectorB") {
        fEdepDetB += edep;
    }

    G4double global_time = step->GetPreStepPoint()->GetGlobalTime();

    // Track first and last hit time
    if (fEdepDetA > 0. && fFirstHitTimeA < 0.) {
        fFirstHitTimeA = global_time;
    }
    fLastHitTimeA = global_time;
}
```

### EventAction

```cpp
void EventAction::BeginOfEventAction(const G4Event*) {
    fEdepDetA = 0.;  fEdepDetB = 0.;
    fFirstHitTimeA = -1.;  fLastHitTimeA = 0.;
}

void EventAction::EndOfEventAction(const G4Event* event) {
    auto* primary = event->GetPrimaryVertex()->GetPrimary();
    G4String particle = primary->GetParticleDefinition()->GetParticleName();

    // Pre-dump analysis: check if event is "interesting"
    if (fEdepDetA > fThreshold) {
        fGoodEvents++;
    }

    // Write to ntuple / CSV / DuckDB
    auto* am = G4AnalysisManager::Instance();
    am->FillNtupleIColumn(0, event->GetEventID());
    am->FillNtupleDColumn(1, fEdepDetA / MeV);
    am->FillNtupleDColumn(2, fEdepDetB / MeV);
    am->FillNtupleDColumn(3, fFirstHitTimeA / ns);
    am->FillNtupleDColumn(4, (fLastHitTimeA - fFirstHitTimeA) / ns);
    am->FillNtupleSColumn(5, particle);
    am->AddNtupleRow();
}
```

---

## Recipe 2: Waveform Histogram (Time-Binned Energy)

**Use when:** Preserving time-domain structure without per-event time
reordering in post-analysis. Accumulates energy deposits into fixed
time bins within each event.

**Why:** If you dump every step individually, you must sort by time in
post-analysis to build a waveform. Pre-binning eliminates this.

### Setup

```cpp
// In EventAction or SteppingAction header
static const G4int kNumTimeBins = 256;
G4double fWaveform[kNumTimeBins];
G4double fTimeBinWidth;   // e.g. 0.5 * ns
G4double fWaveformStart;  // e.g. 0.0 * ns
```

### SteppingAction

```cpp
void SteppingAction::UserSteppingAction(const G4Step* step) {
    G4double edep = step->GetTotalEnergyDeposit();
    if (edep <= 0.) return;

    G4String vol_name =
        step->GetPreStepPoint()->GetPhysicalVolume()->GetName();
    if (vol_name != "Scintillator") return;

    G4double t = step->GetPreStepPoint()->GetGlobalTime();
    G4int bin = (G4int)((t - fWaveformStart) / fTimeBinWidth);
    if (bin >= 0 && bin < kNumTimeBins) {
        fWaveform[bin] += edep;
    }
}
```

### EventAction

```cpp
void EventAction::EndOfEventAction(const G4Event* event) {
    // Option A: Write waveform as a G4AnalysisManager vector column
    auto* am = G4AnalysisManager::Instance();
    am->FillNtupleIColumn(0, event->GetEventID());
    for (G4int i = 0; i < kNumTimeBins; i++) {
        am->FillNtupleDColumn(1 + i, fWaveform[i] / MeV);
    }
    am->AddNtupleRow();

    // Option B: Fill a histo directly in G4AnalysisManager
    // (if using ROOT, the histogram is stored in the output file)
    G4double bin_center = 0.;
    for (G4int i = 0; i < kNumTimeBins; i++) {
        bin_center = (i + 0.5) * fTimeBinWidth;
        if (fWaveform[i] > 0.) {
            am->FillH1(0, bin_center, fWaveform[i] / MeV);
        }
    }

    // Reset for next event
    for (G4int i = 0; i < kNumTimeBins; i++) fWaveform[i] = 0.;
}
```

### Ntuple Setup (Option A — fixed-length vector columns)

```cpp
// In RunAction constructor
auto* am = G4AnalysisManager::Instance();
am->CreateNtuple("waveform", "Time-binned waveform");
am->CreateNtupleIColumn("event_id");
for (G4int i = 0; i < kNumTimeBins; i++) {
    am->CreateNtupleDColumn("bin_" + std::to_string(i));
}
am->FinishNtuple();
```

### Readback

```python
# Python: reconstruct the waveform for event 0
import uproot
f = uproot.open("output.root")
arr = f["waveform"].arrays(library="np")
bin_cols = [c for c in arr.dtype.names if c.startswith("bin_")]
waveform_0 = np.array([arr[c][0] for c in bin_cols])
import matplotlib.pyplot as plt
plt.plot(np.arange(len(waveform_0)) * 0.5, waveform_0)  # 0.5 ns bins
plt.xlabel("Time (ns)"); plt.ylabel("Energy (MeV)")
plt.show()
```

---

## Recipe 3: Per-Event Aggregates

Compute summary statistics per event before writing. This drastically
reduces output rows compared to per-step dumps.

### Aggregatable Fields

| Aggregate | Computing | Use Case |
|-----------|-----------|----------|
| `edep_sum` | `sum(step->GetTotalEnergyDeposit())` | Total energy per event |
| `edep_max` | `max(step->GetTotalEnergyDeposit())` | Peak energy deposit |
| `hit_count` | Count of steps with `edep > 0` | Hit multiplicity |
| `first_hit_time` | `min(global_time)` where `edep > 0` | Timing |
| `last_hit_time` | `max(global_time)` where `edep > 0` | Pulse width |
| `track_count` | Count of unique `track->GetTrackID()` | Track multiplicity |
| `primary_ke` | `track->GetVertexKineticEnergy()` for `parent_id == 0` | Input energy |

### Aggregation Pattern

```cpp
void SteppingAction::UserSteppingAction(const G4Step* step) {
    G4double edep = step->GetTotalEnergyDeposit();
    if (edep <= 0.) return;

    fEventEdepSum += edep;
    if (edep > fEventEdepMax) fEventEdepMax = edep;
    fEventHitCount++;

    G4double t = step->GetPreStepPoint()->GetGlobalTime();
    if (fEventFirstHitTime < 0.) fEventFirstHitTime = t;
    fEventLastHitTime = t;

    fEventTrackIDs.insert(step->GetTrack()->GetTrackID());
}
```

---

## Recipe 4: Per-Run Statistics (G4Accumulable)

Use `G4Accumulable` for thread-safe statistical aggregation across all
events. Results are printed to terminal or written as a separate summary.

```cpp
// In RunAction header
#include <G4Accumulable.hh>
G4Accumulable<G4double> fSumEdep;
G4Accumulable<G4double> fSumEdep2;
G4Accumulable<G4int> fEventCount;

// In RunAction constructor
void RunAction::RunAction() {
    G4AccumulableManager* am = G4AccumulableManager::Instance();
    am->RegisterAccumulable(fSumEdep);
    am->RegisterAccumulable(fSumEdep2);
    am->RegisterAccumulable(fEventCount);
    // Reset does nothing until values are set via .Merge()
}

// In EventAction::EndOfEventAction
void EventAction::EndOfEventAction(const G4Event*) {
    fRunAction->fSumEdep += fEdepDetA;
    fRunAction->fSumEdep2 += fEdepDetA * fEdepDetA;
    fRunAction->fEventCount += 1;
}

// In RunAction::EndOfRunAction
void RunAction::EndOfRunAction(const G4Run*) {
    G4AccumulableManager* am = G4AccumulableManager::Instance();
    am->Merge();

    G4int n = fEventCount.GetValue();
    G4double sum = fSumEdep.GetValue() / MeV;
    G4double sum2 = fSumEdep2.GetValue() / (MeV * MeV);
    G4double mean = (n > 0) ? sum / n : 0.;
    G4double rms = (n > 1) ? std::sqrt((sum2 - sum * sum / n) / (n - 1)) : 0.;

    G4cout << "=== Run Summary ===" << G4endl;
    G4cout << "Events:        " << n << G4endl;
    G4cout << "Mean Edep:     " << mean << " ± " << rms << " MeV" << G4endl;
}
```

---

## Recipe 5: Energy Spectrum Histogram

Fill a histogram on-the-fly from per-event totals. The histogram is
embedded in the ROOT output file or saved at end of run.

```cpp
// In RunAction constructor — define histogram
auto* am = G4AnalysisManager::Instance();
am->CreateH1("edep_spec", "Energy Deposit Spectrum",
             100, 0., 10., "MeV");

// In EventAction::EndOfEventAction — fill per event
am->FillH1(0, fEventEdepSum / MeV);

// The histogram is automatically written to the output file
// by RunAction::EndOfRunAction via am->Write().
```

---

## Recipe 6: Timing Histogram (First Hit Time)

Measure time-of-flight or timing resolution by histogramming the first
energy deposit time per event.

```cpp
// In RunAction constructor
am->CreateH1("t0", "First Hit Time", 200, 0., 100., "ns");

// In EventAction::EndOfEventAction
if (fEventFirstHitTime > 0.) {
    am->FillH1(1, fEventFirstHitTime / ns);
}
```

---

## When to Apply Each Recipe

| Situation | Recipe |
|-----------|--------|
| Single counter, no waveform needed | 1 (Counter Accumulator) + 4 (Statistics) |
| Waveform digitizer, time structure matters | 2 (Waveform Histogram) + 4 (Statistics) |
| Calorimeter, energy resolution study | 3 (Aggregates) + 5 (Spectrum) + 4 |
| ToF / timing detector | 3 (first/last hit time) + 6 (Timing Histogram) |
| Step-by-step debug log | Skip in-sim analysis, use Recipe C verbose logger directly |
