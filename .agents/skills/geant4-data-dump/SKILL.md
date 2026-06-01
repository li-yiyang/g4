---
name: geant4-data-dump
description: >
  Use when the user wants to add data extraction hooks to Geant4 UserActions,
  dump simulation results to a file, generate a data specification report,
  perform simple in-simulation analysis (counter accumulation, waveform
  histogram, energy spectrum, timing histogram) before writing output,
  set up sensitive detectors with hit output, choose between ROOT/CSV/DuckDB/
  custom binary output formats, implement a step-by-step tracking debug logger,
  or add per-event/per-step data recording. Triggers on "dump data", "data
  dumper", "extract hits", "output to file", "save simulation results", "data
  output format", "data spec", "report template", "sensitive detector",
  "hit collection", "HitMap", "DataDump", "output CSV", "write to ROOT",
  "duckdb", "binary output", "tracking logger", "debug logger", "record hits",
  "simple analysis", "pre-dump analysis", "waveform histogram",
  "counter accumulation", "energy spectrum", "timing histogram".
metadata:
  pattern: pipeline
  steps: "6"
---

# Geant4 Data Dump

Add data extraction hooks to Geant4 UserActions with a choice of output
format and data schema. Perform simple in-simulation analysis (counter
accumulation, waveform histograms, energy/timing spectra) before writing
to file, then generate a complete data specification report covering
header metadata, body slot definitions, and analysis instructions.

Covers sensitive detectors, hit collections, primitive scorers,
command-based scoring, and raw step/track access.

**When loaded, ask the user questions to gather requirements before
writing code.** Never assume the output format, data schema, or which
action hooks to instrument.

---

## Style Guide

Generated code follows project conventions:

- **snake_case** for variables and file names
- **Header:** `.hh`, include guard `#ifndef FOO` / `#define FOO`
- **Action classes:** `RunAction`, `EventAction`, `SteppingAction`,
  `TrackingAction`
- **G4AnalysisManager:** use `auto* am = G4AnalysisManager::Instance()`
- **Units:** always append ` / MeV`, ` / ns`, ` / mm` when writing
  values; prefer `G4BestUnit` in `G4cout` but plain division in file output

---

## Interactive Workflow

Follow phases 1–6 in order. At each phase, ask questions, get
confirmation, then generate code.

### Phase 1 — Data Source Discovery

Reference: `references/action-hooks.md` (hook signatures + data access)

Ask:

1. **Which action hooks to instrument?**
   - **`SteppingAction`** — per-step data. Most granular. Full access to
     `G4Step`, `G4Track`, `PreStepPoint`, `PostStepPoint`.
   - **`EventAction`** — per-event data. Combine step data; access hits
     collections. Good for counter-detector or aggregate output.
   - **`TrackingAction`** — per-track data. Capture track creation
     (`PreUserTrackingAction`) and termination (`PostUserTrackingAction`).
   - **`RunAction`** — run-level. Open/close files, write metadata.
2. **Data collection method?**
   - **`SteppingAction` direct access** — `step->GetTotalEnergyDeposit()`,
     `step->GetTrack()->GetTrackID()`, etc. No hit class needed.
   - **Sensitive detector + custom hit class** — `G4VSensitiveDetector`
     with a `G4VHit` subclass. Data flows through `ProcessHits()` →
     `G4THitsCollection` → `EventAction`.
   - **`G4MultiFunctionalDetector` + primitive scorers** — pre-built
     scorers (`G4PSEnergyDeposit`, `G4PSTrackLength`, etc.). Results in
     `G4THitsMap<double>` retrieved in `EventAction`.
   - **Command-based scoring** (`/score/*`) — no C++ code for extraction;
     all configuration in macro files. CSV output built-in.

   See `references/scoring-methods.md` for detailed code patterns for
   each method.

### Phase 2 — Schema Planning

Reference: `references/schema-recipes.md`

Ask:

1. **What type of detector/data?** Choose a recipe or define custom:
   - **Recipe A — Counter Detector:** Per-event scalar. `event_id`,
     `detector_id` (optional), `time` (optional),
     `edep`/`photon_cnt`/`adc_value`, `particle` (input particle from
     particle gun), `track_id` (optional), `volume_name` (optional).
   - **Recipe B — Waveform Recorder:** Per-event header
     (`event_id`, `trigger_time`, `n_samples`, `sample_interval`) + per-
     sample body (`time_i`, `adc_value_i`). Long-format or header-body
     split.
   - **Recipe C — Verbose Debug Logger:** One row per step.
     20+ columns: `track_id`, `step_number`, `pdg`, `parent_pdg`,
     `kinetic_energy`, `momentum`, `position` (local + world), `time`,
     `step_length`, `track_length`, `energy_deposited`, `process_id`,
     `process_name`, `volume_name`, `volume_copy`, `status`, etc.
   - **Custom** — user defines exact columns.
2. **Header metadata?** Simulation config in output?
   - `random_seed`, `physics_list`, `n_events`, `primary_particle`,
     `primary_energy`, `detector_name`, `run_date`.
3. **Confirm the schema** with a table/list of column names, types, and
   whether each is required or optional. Revise before proceeding.

### Phase 2.5 — In-Simulation Simple Analysis

Reference: `references/simple-analysis.md`

**Generate before the output writer.** Performing analysis in-simulation
reduces data volume and eliminates time-consuming post-processing
(e.g. time reordering for waveforms).

Ask:

1. **Counter accumulation?** Sum `GetTotalEnergyDeposit()` per detector
   volume, compute per-event `edep` scalars (simulates ADC readout).
2. **Waveform histogram?** Bin energy deposits into fixed time bins per
   event. Avoids sorting in post-analysis. Choose number of bins and
   bin width. Emit as a fixed-length vector column in the ntuple or a
   `G4AnalysisManager` H1 histogram.
3. **Per-event aggregates?** `edep_sum`, `edep_max`, `hit_count`,
   `first_hit_time`, `last_hit_time`, `track_count`.
4. **Energy spectrum?** Fill a `G4AnalysisManager` H1 from per-event
   `edep` totals — embedded in the ROOT output file.
5. **Timing histogram?** H1 of first-hit time per event.
6. **Per-run statistics?** Use `G4Accumulable<G4double>` for
   thread-safe sum/sum²/event-count → print mean ± RMS in
   `EndOfRunAction`.

**Decision guidance:**

| Detector Type | Recommended Analysis |
|---------------|---------------------|
| Single counter | Recipe 1 (Counter) + Recipe 4 (Statistics) |
| Calorimeter | Recipe 3 (Aggregates) + Recipe 5 (Spectrum) + Recipe 4 |
| ToF / timing | Recipe 3 (first/last hit) + Recipe 6 (Timing Histo) |
| Waveform digitizer | Recipe 2 (Waveform Histo) + Recipe 4 |
| Debug logger | Skip — use Recipe C verbose logger directly |

### Phase 3 — Output Format Selection

Reference: `references/output-formats.md`

Ask:

1. **Which output format?** Present tradeoffs:

   | Format | Best for |
   |--------|----------|
   | **G4AnalysisManager** (ROOT ntuple + histos) | In-simulation analysis + downstream ROOT. Thread-safe. |
   | **CSV** (`std::ofstream`) | Small test runs, zero deps, quick inspection. |
   | **DuckDB** | SQL analysis, large data, embedded DB. |
   | **Custom binary** | Max I/O performance, custom pipeline. |

2. **For DuckDB:** Plan table schema (`CREATE TABLE` DDL) → ask user
   to confirm → add `find_package(DuckDB REQUIRED)` + `target_link_libraries`
   to `CMakeLists.txt` → implement `duckdb::Connection` INSERTs.
3. **For custom binary:** Define header layout (magic, version, metadata)
   and body row struct → ask user to confirm → implement writer in C++
   → offer reader template in C or Python based on user preference.
4. **For CSV:** Decide single-file or per-thread files (MT mode). Header
   row with column names recommended.

### Phase 4 — Code Generation

After all answers confirmed, generate code in this order:

```
1. CMakeLists.txt update (if new dependencies: DuckDB, etc.)
2. Pre-dump analysis accumulators (counter, waveform, aggregates, histograms)
3. Header metadata struct/class (if custom binary or DuckDB)
4. Action hook implementation (SteppingAction → EventAction → RunAction,
   or TrackingAction → EventAction → RunAction, depending on source)
5. File open/close in RunAction::BeginOfRunAction/EndOfRunAction
6. Reader script (Python or C) — only for custom binary or DuckDB
```

- **Existing classes are modified**, not replaced. Add data members
  and implement empty hooks.
- `RunAction` is the shared state object (inject into `EventAction` and
  `SteppingAction` via constructor — see `g4.cc` for the pattern).
- For `G4AnalysisManager`, define histograms/ntuples in `RunAction`
  constructor; open file in `BeginOfRunAction`; fill in
  `EventAction::EndOfEventAction`; close in `EndOfRunAction`.
- Pre-dump analysis accumulators go **before** the output writer so
  derived fields are available for ntuple columns.

### Phase 5 — Data Specification Report

Reference: `references/report-template.md`

After all code is generated and confirmed, produce a filled data
specification report. The template covers:

1. **Data header** — simulation metadata table (seed, physics list,
   detector name, n_events, primary particle/energy, run date)
2. **Data body (slot definitions)** — table with columns: slot name,
   type, unit, description, Geant4 source API, required/optional
3. **Pre-dump analysis** — list of in-simulation analyses applied
   (from Phase 2.5)
4. **How to load/read/analyze** — format-specific reader snippets
   (ROOT→uproot, CSV→pandas, DuckDB→SQL, Binary→struct) plus
   suggested analysis queries
5. **Known limitations** — caveats about the schema or format

Load the template from `references/report-template.md`, fill all
`{{PLACEHOLDER}}` markers from the answers gathered in Phases 1–4,
and include the complete report in the response.

---

## Quick Reference: G4AnalysisManager Setup (Counter Detector)

```cpp
// RunAction constructor
auto* am = G4AnalysisManager::Instance();
am->CreateNtuple("hits", "Detector hits");
am->CreateNtupleIColumn("event_id");
am->CreateNtupleSColumn("detector_id");
am->CreateNtupleDColumn("time_ns");
am->CreateNtupleDColumn("edep_MeV");
am->CreateNtupleSColumn("particle");
am->FinishNtuple();

// RunAction::BeginOfRunAction
am->OpenFile("output.root");

// EventAction::EndOfEventAction
am->FillNtupleIColumn(0, event->GetEventID());
am->FillNtupleSColumn(1, fDetectorID);    // ensure nn
am->FillNtupleDColumn(2, fTime / ns);
am->FillNtupleDColumn(3, fEdep / MeV);
am->FillNtupleSColumn(4, fParticleName);
am->AddNtupleRow();

// RunAction::EndOfRunAction
am->Write();
am->CloseFile();
```

## Quick Reference: SteppingAction Energy Accumulation

```cpp
void SteppingAction::UserSteppingAction(const G4Step* step) {
    G4double edep = step->GetTotalEnergyDeposit();
    if (edep <= 0.) return;
    G4String vol_name =
        step->GetPreStepPoint()->GetPhysicalVolume()->GetName();
    if (vol_name == "Target") fEdepTarget += edep;
}
```

## Quick Reference: Sensitive Detector Hit Extraction

```cpp
// In EventAction::EndOfEventAction
G4HCofThisEvent* hce = event->GetHCofThisEvent();
G4int coll_id = G4SDManager::GetSDMpointer()
    ->GetCollectionID("myMFD/eDep");
auto* evt_map = static_cast<G4THitsMap<G4double>*>(hce->GetHC(coll_id));
for (auto& [copy_nb, val_ptr] : *evt_map->GetMap()) {
    G4double edep = *val_ptr;
}
```

## Quick Reference: Verbose Step Logger (One Column Pattern)

```cpp
fDebugFile
    << event_id << ","
    << track->GetTrackID() << ","
    << track->GetCurrentStepNumber() << ","
    << particle->GetPDGEncoding() << ","
    << parent_pdg << ","
    << particle->GetParticleName() << ","
    << pre->GetKineticEnergy() / MeV << ","
    << pre->GetPosition().x() / mm << ","
    << step->GetTotalEnergyDeposit() / MeV << ","
    << proc_name << ","
    << touchable->GetVolume()->GetName()
    << std::endl;
```

## Quick Reference: Counter Accumulation + Per-Run Stats

```cpp
// SteppingAction — accumulate per volume
void SteppingAction::UserSteppingAction(const G4Step* step) {
    G4double edep = step->GetTotalEnergyDeposit();
    if (edep <= 0.) return;
    if (step->GetPreStepPoint()->GetPhysicalVolume()->GetName() == "Target")
        fEdepTarget += edep;
}

// EventAction — finalize per-event
void EventAction::EndOfEventAction(const G4Event* event) {
    fRunAction->fSumEdep += fEdepTarget;
    fRunAction->fSumEdep2 += fEdepTarget * fEdepTarget;
    fRunAction->fEventCount += 1;
    // ... fill ntuple or write CSV ...
}

// RunAction — print statistics
void RunAction::EndOfRunAction(const G4Run*) {
    G4int n = fEventCount.GetValue();
    G4double sum = fSumEdep.GetValue() / MeV;
    G4double sum2 = fSumEdep2.GetValue() / (MeV * MeV);
    G4double mean = (n > 0) ? sum / n : 0.;
    G4double rms = (n > 1)
        ? std::sqrt((sum2 - sum * sum / n) / (n - 1)) : 0.;
    G4cout << "Mean Edep: " << mean << " ± " << rms << " MeV" << G4endl;
}
```

## Quick Reference: Waveform Histogram (Time-Binned)

```cpp
// SteppingAction — bin into fixed time slots
static const G4int kN = 128;
G4double waveform[kN] = {};
G4double bin_w = 1.0 * ns;
G4double t0 = 0.0 * ns;

void SteppingAction::UserSteppingAction(const G4Step* step) {
    G4double edep = step->GetTotalEnergyDeposit();
    if (edep <= 0.) return;
    G4int bin = (G4int)((step->GetPreStepPoint()->GetGlobalTime() - t0) / bin_w);
    if (bin >= 0 && bin < kN) waveform[bin] += edep;
}

// EventAction — emit waveform vector in ntuple
void EventAction::EndOfEventAction(const G4Event* event) {
    auto* am = G4AnalysisManager::Instance();
    am->FillNtupleIColumn(0, event->GetEventID());
    for (G4int i = 0; i < kN; i++)
        am->FillNtupleDColumn(1 + i, waveform[i] / MeV);
    am->AddNtupleRow();
    for (G4int i = 0; i < kN; i++) waveform[i] = 0.;  // reset
}
```

---

## Multi-Threading

- `G4AnalysisManager` is thread-safe; `SetNtupleMerging(true)` for ROOT.
- `G4AccumulableManager::Merge()` for `G4Accumulable` values.
- CSV/`std::ofstream`: use `G4Threading::G4GetThreadId()` in filename.
- DuckDB: one `duckdb::Connection` per thread, or single connection with
  mutex.
- Custom binary: per-thread files, merge post-run, or worker→master queue.

Always ask whether multi-threading is in use — if it is, adapt the output
strategy accordingly.

---

## Output Format Decision Flowchart

```
Large data volume (>100k events)?
├─ Yes → Need SQL analysis?
│         ├─ Yes → DuckDB
│         └─ No  → Need ROOT histogramming?
│                   ├─ Yes → G4AnalysisManager (ROOT)
│                   └─ No  → Custom binary
└─ No  → Need downstream ROOT analysis?
          ├─ Yes → G4AnalysisManager (ROOT)
          └─ No  → Quick inspection / zero deps?
                    ├─ Yes → CSV
                    └─ No  → G4AnalysisManager (ROOT) — still the safe default
```
