---
name: geant4-analyzer
description: >
  Load when the user wants to analyze Geant4 simulation results, generate analysis
  reports, compute detector properties, analyze energy spectra, evaluate efficiency,
  or validate against theoretical models.
metadata:
  pattern: pipeline
  steps: "9"
---

# Geant4 Analyzer

Analyze Geant4 simulation output with external scripts. Perform simple aggregation (counter, waveform, spectrum) inside Geant4 via `geant4-data-dump` first. This skill handles external analysis.

**Every report compares simulation against a simple theoretical model.** Reports saved under `reports/` (subdirs: `img/`, `dat/`, `src/`).

## Interactive Workflow

Follow phases 1–9 in order. Ask questions, get confirmation, proceed.

### Phase 1 — Analysis Type

Present analysis categories. Each maps to a recipe in `references/analysis-recipes.md`.

| # | Category | Typical Output |
|---|----------|---------------|
| 1 | Experimental validation | Overlay plot, chi² comparison |
| 2 | Detector properties | Energy resolution, time resolution, threshold scan |
| 3 | Energy spectrum & peaks | Spectrum histogram, photopeak fit, Compton edge |
| 4 | Efficiency | Intrinsic/absolute efficiency vs. energy |
| 5 | Background & shielding | Background spectrum, attenuation factors |
| 6 | Timing & coincidence | Time spectrum, coincidence window scan |
| 7 | Imaging & positioning | Position reconstruction error, spatial resolution |
| 8 | Radiation damage | Cumulative dose (TID), NIEL |
| 9 | Efficiency corrections | Correction factor curves, self-absorption |
| 10 | Parameter scan & PID | Signal vs. parameter, PID scatter plot |

### Phase 2 — Language & Tooling

Ask: Python (uproot/awkward/numpy/scipy — recommended), ROOT C++, or both. Plotting backend (matplotlib/TCanvas), fitting library (curve_fit/TF1/lmfit/iminuit).

### Phase 3 — Data Source

Determine data origin: existing file (inspect schema), or design schema via `geant4-data-dump`. Validate schema has all columns needed for the analysis type.

### Phase 4 — In-Simulation Analysis Review

| In-Simulation | External (this skill) |
|--------------|----------------------|
| Counter accumulation | Efficiency calculation |
| Energy spectrum H1 | Photopeak fitting, resolution |
| Timing histogram H1 | Coincidence optimization |
| Per-event aggregates | Event selection, background subtraction |

### Phase 5 — Script Generation

Load `references/analysis-recipes.md`. Generate script (`reports/src/analysis.py` or `.C`) with:
1. Data loading 2. Filtering 3. Theoretical model (formula, expected values)
4. Computation 5. Visualization → `reports/img/` 6. Data → `reports/dat/`

Python skeleton:
```python
import uproot, numpy as np, matplotlib.pyplot as plt
from scipy.optimize import curve_fit

f = uproot.open("output.root")
arr = f["ntuple_name"].arrays(library="np")
mask = arr["edep_MeV"] > 0.1
edep = arr["edep_MeV"][mask]

# Theory: define expected values / simple model

fig, ax = plt.subplots()
ax.hist(edep, bins=100, histtype="step")
ax.set_xlabel("Energy deposit (MeV)")
fig.savefig("reports/img/spectrum.png", dpi=150)
np.savetxt("reports/dat/spectrum.csv", ...)
```

### Phase 6 — Run & Verify

Execute the script. Confirm it completes without errors. Verify output files exist.

### Phase 7 — Generate Report

Load `references/report-template.md`. Fill template with: simulation conditions, theoretical model, results (1-2 tables, 1-2 plots), conclusion. Save as `reports/analysis_report.md`.

### Phase 8 — Verification

Critically examine: does the result match theory within tolerance? Do plots make physical sense (axis ranges, peak positions)? Are there artifacts (negative energies, energies above incident, negative times)? If checks fail, load `geant4-planer` to review detector, physics, or analysis.

### Phase 9 — User Validation

Present report. Ask if user wants to add analysis types, adjust parameters, or regenerate any phase.

## Cross-Skill Integration

| Skill | Used When |
|-------|-----------|
| `geant4-data-dump` | Phase 3: design data schema |
| `geant4-planer` | Phase 8: verification fails — review detector/physics/analysis |
| `plot-style` | Phase 5/7: publication-quality plotting conventions |

## Key Example References

| Example | Path | Best For |
|---------|------|----------|
| B4a | `basic/B4/B4a/` | In-simulation histo + ntuple prototype |
| B4c | `basic/B4/B4c/` | Sensitive detector hits → per-event energy |
| AnaEx01 | `extended/analysis/AnaEx01/` | `HistoManager` pattern, multi-format output |
| AnaEx03 | `extended/analysis/AnaEx03/` | Multi-run file management |
| B1Con | `extended/analysis/B1Con/` | Statistical convergence |

See `references/example-map.md` for detailed task-to-example mapping.

## Quick Reference

| Task | Python | ROOT |
|------|--------|------|
| Photopeak fit | `scipy.optimize.curve_fit` | `TF1("gaus")` |
| Energy resolution | σ/E × 100% from fit | TF1::GetParameter |
| Efficiency | N_detected / N_incident | TEfficiency |
| Compton edge | Half-height of step | — |
| Background subtract | `scipy.interpolate` | TH1::Add(hist, -1) |
| Time resolution | numpy.std | TF1 fit |
| Attenuation | exp(-μx) fit | TGraph::Fit("expo") |
| Dose | sum(edep) / mass | — |
