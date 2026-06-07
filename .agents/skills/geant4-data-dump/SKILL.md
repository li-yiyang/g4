---
name: geant4-data-dump
description: >
  Load when the user wants to add data extraction to Geant4 UserActions, dump
  simulation results to file, set up sensitive detectors, choose output formats
  (ROOT/CSV/DuckDB), or add per-event/per-step recording.
metadata:
  pattern: pipeline
  steps: "6"
---

# Geant4 Data Dump

Add data extraction hooks to Geant4 UserActions. Covers sensitive detectors, hit collections, primitive scorers, command-based scoring, and raw step/track access. **Ask questions before writing code — never assume output format, schema, or action hooks.**

## Interactive Workflow

Follow phases 1–6 in order. Ask, confirm, generate.

### Phase 1 — Data Source Discovery

Reference: `references/action-hooks.md`

Ask which action hooks to instrument: `SteppingAction` (per-step, most granular), `EventAction` (per-event aggregates), `TrackingAction` (per-track), `RunAction` (file open/close, metadata).

Data collection method: direct step access (no hit class needed), sensitive detector + custom hit, `G4MultiFunctionalDetector` + primitive scorers, or command-based scoring (`/score/*`). See `references/scoring-methods.md` for code patterns.

### Phase 2 — Schema Planning

Reference: `references/schema-recipes.md`

Choose a recipe or define custom:

| Recipe | Type | Typical Columns |
|--------|------|----------------|
| A — Counter | Per-event scalar | `event_id`, `edep`, `particle`, `time` |
| B — Waveform | Per-event header + samples | `event_id`, `n_samples`, `sample_interval`, `adc[i]` |
| C — Verbose Logger | Per-step (20+ cols) | `track_id`, `step`, `pdg`, `edep`, `volume`, `process` |
| Custom | User-defined | — |

Confirm schema: column names, types, required/optional. Ask about header metadata (seed, physics list, n_events, etc.).

### Phase 2.5 — In-Simulation Simple Analysis

Reference: `references/simple-analysis.md`

Perform analysis in-simulation to reduce data volume:

| Detector Type | Recommended |
|---------------|-------------|
| Single counter | Counter accumulation + per-run stats |
| Calorimeter | Aggregates + energy spectrum + stats |
| ToF / timing | First/last hit time + timing histogram |
| Waveform digitizer | Waveform histogram + stats |
| Debug logger | Skip — use verbose logger directly |

Ask: counter accumulation? waveform histogram (bins, bin width)? per-event aggregates (sum, max, count, first/last hit time)? energy/timing spectra? per-run statistics?

### Phase 3 — Output Format

Reference: `references/output-formats.md`

| Format | Best For |
|--------|----------|
| G4AnalysisManager (ROOT) | In-simulation analysis + downstream ROOT. Thread-safe. Default. |
| CSV | Small test runs, zero deps, quick inspection |
| DuckDB | SQL analysis, large data, embedded DB |
| Custom binary | Max I/O performance |

### Phase 4 — Code Generation

Generate in order: CMakeLists.txt update (if new deps) → analysis accumulators → action hook implementation → file open/close in RunAction → reader script (for binary/DuckDB). Existing classes are modified, not replaced.

Pre-dump analysis goes **before** output writer so derived fields are available for ntuple columns.

### Phase 5 — Data Specification Report

Reference: `references/report-template.md`

Fill template with: header metadata table, body slot definitions table, pre-dump analysis list, format-specific reader snippets, known limitations.

## Multi-Threading

- `G4AnalysisManager` is thread-safe; use `SetNtupleMerging(true)` for ROOT.
- CSV: use `G4Threading::G4GetThreadId()` in filename.
- DuckDB: one connection per thread or single connection with mutex.
- Custom binary: per-thread files, merge post-run.

## Output Format Decision

```
Large data (>100k events)?
├─ Yes → SQL analysis? → DuckDB
│         └─ No → ROOT histogramming? → G4AnalysisManager
│                   └─ No → Custom binary
└─ No  → Downstream ROOT? → G4AnalysisManager
          └─ No → Quick inspection? → CSV
                    └─ No → G4AnalysisManager (safe default)
```
