---
name: geant4-analyzer
description: >
  Use when the user wants to analyze Geant4 simulation results, generate analysis
  reports, validate against experimental data, compute detector properties
  (energy/time resolution, dead time, thresholds, crosstalk), analyze energy
  spectra and characteristic peaks (photopeak, Compton, escape peaks),
  evaluate detection efficiency, assess background and shielding, perform timing
  and coincidence analysis, reconstruct imaging/positioning, evaluate radiation
  damage, verify efficiency corrections, conduct parameter scans, develop particle
  identification algorithms, or produce publication-quality analysis plots.
  Triggers on "analyze results", "analysis report", "energy spectrum", "efficiency",
  "background shielding", "timing coincidence", "imaging positioning",
  "radiation damage", "parameter scan", "particle ID", "validate experimental",
  "Compton", "photopeak", "energy resolution", "time resolution", "dead time",
  "calibration", "能谱", "能量分辨率", "探测效率", "本底", "符合".
metadata:
  pattern: pipeline
  steps: "7"
---

# Geant4 Analyzer

Analyze Geant4 simulation output with external scripts. Covers the full
analysis chain: requirement gathering → analysis type selection → language
choice → script generation → report generation.

**Key principle:** Perform simple aggregation (counter, waveform binning,
spectrum histogram) inside Geant4 via `geant4-data-dump` skill first, then
do complex analysis (peak fitting, efficiency curves, PID algorithms) in
external scripts. This skill handles the external analysis.

**When loaded, ask the user questions to gather concrete requirements before
writing any code or reports.** Never assume the analysis objective, output
format, or scripting language.

---

## Style Guide

Generated code follows project conventions:

- **Python**: snake_case, numpy/matplotlib/uproot/awkward stack
- **ROOT C++**: `plotHisto.C` pattern from Geant4 examples
- **File paths**: reference Geant4 output files by name, not hardcoded
- **Unified**: normalize energy to MeV, length to mm, time to ns

---

## Interactive Workflow

Execute phases 1–7 in order. At each phase, ask questions, get confirmation,
then proceed. Do NOT skip or reorder phases.

### Phase 1 — Analysis Type Selection

Present the 10 analysis categories. Ask the user to pick one or more.
Each maps to a recipe in `references/analysis-recipes.md`.

| # | Category | Typical Output |
|---|----------|---------------|
| 1 | **Experimental validation** | Overlay plot, chi² comparison |
| 2 | **Detector properties** | Energy resolution (Gaussian smearing σ), time resolution, threshold scan |
| 3 | **Energy spectrum & peaks** | Energy spectrum histogram, photopeak fit, Compton edge, escape peaks |
| 4 | **Efficiency** | Intrinsic/absolute efficiency vs. energy, angular dependence |
| 5 | **Background & shielding** | Background spectrum, shielding attenuation factors, source identification |
| 6 | **Timing & coincidence** | Time spectrum, coincidence time window scan, lifetime spectrum |
| 7 | **Imaging & positioning** | Position reconstruction error, point spread function, spatial resolution |
| 8 | **Radiation damage** | Cumulative dose (TID), NIEL, displacement damage vs. fluence |
| 9 | **Efficiency corrections** | Correction factor curves, self-absorption correction, coincidence summing |
| 10 | **Parameter scan & PID** | Signal vs. parameter curves, PID scatter plot, ROC curves |

After selection, load `references/example-map.md` to show relevant Geant4
official examples for the chosen analysis type.

**Gate:** User confirms analysis objective(s) before proceeding.

### Phase 2 — Language & Tooling Choice

Ask:

1. **Which scripting language?**
   - **Python** (recommended): uproot + awkward + numpy + scipy + matplotlib.
     Zero compilation, rich ecosystem for fitting and statistics.
   - **ROOT C++ macros**: Traditional `.C` files run in `root -l`. Good for
     direct TTree::Draw, TF1 fitting, TCanvas output.
   - **Both**: Python for data processing + ROOT for specialized histogramming.
2. **Plotting backends?** matplotlib (Python), ROOT TCanvas (C++), or
   plotly/bokeh for interactive HTML.
3. **Fitting library?** `scipy.optimize.curve_fit` (Python), ROOT TF1 (C++),
   `lmfit` (Python), or `iminuit` (Python).

**Reference example:** For ROOT C++, show `B4a/plotHisto.C` pattern (TFile
→ TH1D → Draw). For Python/uproot, show:
```python
import uproot, numpy as np, matplotlib.pyplot as plt
f = uproot.open("output.root")
arr = f["hits"].arrays(library="np")
plt.hist(arr["edep_MeV"], bins=100); plt.xlabel("Edep (MeV)")
```

**Gate:** User confirms language and tooling.

### Phase 3 — Data Source Integration

Determine where the data comes from:

1. **Existing output file?** Ask for path and format (`.root`, `.csv`, `.hdf5`).
   Inspect the data schema:
   - For ROOT: `uproot.open(f).keys()` or `TFile::ls()`
   - For CSV: `pd.read_csv(f).columns` or `head -1`
   - For DuckDB: `duckdb.connect(f).execute("PRAGMA table_info('name')")`
2. **Need to design data schema?** If no output file exists yet, delegate to
   **`geant4-data-dump`** skill. Have the user go through its Phase 1–2
   (data source + schema planning) for the analysis-required columns. Then
   return here.
3. **Validate schema completeness:** Check that the output file contains all
   columns needed for the chosen analysis type. For each analysis recipe in
   `references/analysis-recipes.md`, verify required data slots exist.
   If columns are missing, either:
   - Add them via `geant4-data-dump` skill modification
   - Note limitations in the final report

**Gate:** Data availability confirmed and schema validated.

### Phase 4 — Pre-Dump Analysis Review

Review which in-simulation analysis should be performed (or was performed)
by the `geant4-data-dump` skill:

| In-Simulation Analysis | External Analysis (this skill) |
|------------------------|-------------------------------|
| Counter accumulation per volume | Efficiency calculation, calibration |
| Waveform time-binning | Pulse shape analysis, rise-time fitting |
| Energy spectrum H1 | Photopeak fitting, resolution extraction |
| Timing histogram H1 | Coincidence window optimization |
| Per-event aggregates (sum, max) | Event selection, background subtraction |
| Per-run statistics (mean ± RMS) | Convergence testing, significance tests |

If in-simulation analysis hasn't been performed yet, recommend running it
first (data-dump Phase 2.5). This reduces data volume and speeds up
external analysis.

**Gate:** In-simulation vs external split confirmed.

### Phase 5 — Script Generation

Generate the external analysis script. Load `references/analysis-recipes.md`
for code patterns. Output structure:

1. **Data loading** — Read file, extract arrays/columns
2. **Data filtering** — Apply cuts (energy threshold, volume selection, event
   quality)
3. **Computation** — Perform the analysis (fitting, efficiency calculation,
   background subtraction, etc.)
4. **Visualization** — Produce plots with labels, legends, units
5. **Output** — Save figures (`.png`, `.pdf`), print summary statistics

**Python skeleton:**
```python
import uproot, numpy as np, matplotlib.pyplot as plt
from scipy.optimize import curve_fit

# 1. Load data
f = uproot.open("output.root")
arr = f["ntuple_name"].arrays(library="np")

# 2. Filter
mask = arr["edep_MeV"] > 0.1
edep = arr["edep_MeV"][mask]

# 3. Compute
# ... analysis-specific computation ...

# 4. Plot
fig, ax = plt.subplots()
ax.hist(edep, bins=100, histtype="step")
ax.set_xlabel("Energy deposit (MeV)")
ax.set_ylabel("Counts")
fig.savefig("analysis_result.png", dpi=150)
```

**ROOT C++ skeleton:**
```cpp
void analysis() {
    TFile f("output.root");
    TNtuple* nt = (TNtuple*)f.Get("ntuple_name");
    TCanvas* c = new TCanvas("c", "", 800, 600);
    nt->Draw("edep_MeV");
    c->SaveAs("analysis_result.png");
}
```

Generate the complete, runnable script. Include comments explaining each
step. Print the script in the response or offer to write it to a file.

**Gate:** User confirms the script content.

### Phase 6 — Analysis Report Generation

Load `references/report-template.md`. Fill all `{{PLACEHOLDER}}` markers
from the answers gathered in Phases 1–5. The report covers:

1. **Analysis objective** — What was analyzed and why
2. **Methodology** — Algorithm, formulas, assumptions
3. **Data source** — File format, schema, run parameters
4. **Results** — Key findings, statistical significance
5. **Plots** — Description of each generated figure
6. **Convergence** — If applicable, B1Con-style convergence statistics
   (mean stability, R < 0.1, VOV monotonic decrease)
7. **Limitations & caveats** — Data quality issues, assumptions, missing
   corrections
8. **Script usage** — How to run the analysis script, dependencies

Include the complete report in the response.

**Gate:** User reviews report and confirms.

### Phase 7 — Validation & Iteration

Ask the user:

1. "Did the script run successfully? Are the generated plots as expected?"
2. "Would you like to add another analysis type, adjust parameters, or
   regenerate any phase?"
3. "Are there additional detector effects (Gaussian smearing, dead time)
   to incorporate?"

Loop back to the relevant phase if revisions are needed. Otherwise, the
analysis is complete.

---

## When to Use

- After running a Geant4 simulation with data output
- When the user asks to "analyze results", "plot energy spectrum",
  "calculate efficiency", "fit photopeak", "validate with experiment"
- When the user wants to generate an analysis report for a paper or
  presentation
- When parameter scanning across multiple simulation runs

## When NOT to Use

- For Geant4 in-simulation analysis (histograms, accumulables) — use
  **`geant4-data-dump`** skill Phase 2.5
- For detector geometry construction questions — use
  **`geant4-detector-construction`** skill
- For physics list configuration — use
  **`geant4-choose-physics-list`** skill
- For visualization of geometry/tracks — use
  **`geant4-visualization`** skill
- For project-level planning — use **`geant4-planer`** skill

---

## Cross-Skill Integration

| Skill | Used When |
|-------|-----------|
| `geant4-data-dump` | Phase 3: design data schema if no output file exists |
| `geant4-planer` | User needs full project scope beyond analysis |

---

## Key Geant4 Example References

All examples under `/Users/ryo/Sources/geant4-11.4.1/examples/`:

| Example | Path | Best For |
|---------|------|----------|
| B4a | `basic/B4/B4a/` | In-simulation histo + ntuple prototype |
| B4b | `basic/B4/B4b/` | Per-run statistics (mean ± RMS) |
| B4c | `basic/B4/B4c/` | Sensitive detector hits → per-event energy |
| B4d | `basic/B4/B4d/` | Vector accumulables, multi-threaded stats |
| AnaEx01 | `extended/analysis/AnaEx01/` | `HistoManager` pattern, multi-format output |
| AnaEx02 | `extended/analysis/AnaEx02/` | Direct ROOT interface |
| AnaEx03 | `extended/analysis/AnaEx03/` | Multi-run file management, UI commands |
| B1Con | `extended/analysis/B1Con/` | `G4ConvergenceTester` statistical convergence |

See `references/example-map.md` for a detailed mapping of analysis tasks to
example code snippets.

---

## Quick Reference

| Analysis Task | Key Algorithm | Python Lib | ROOT Func |
|--------------|---------------|------------|-----------|
| Photopeak fit | Gaussian + linear background | `scipy.optimize.curve_fit` | `TF1("gaus")` |
| Energy resolution | σ/E × 100% from Gaussian fit | numpy | TF1::GetParameter |
| Efficiency | N_detected / N_incident | numpy | TEfficiency |
| Compton edge | Half-height of step | numpy | — |
| Background subtract | Sideband interpolation | `scipy.interpolate` | TH1::Add(hist, -1) |
| Time resolution | σ_t of time difference | numpy.std | TF1 fit |
| Coincidence | AND of two detector triggers | numpy.logical_and | — |
| Attenuation | I = I₀ exp(-μx) fit | `scipy.optimize.curve_fit` | TGraph::Fit("expo") |
| Spatial resolution | σ of (x_reco − x_true) | numpy.std | TH2::FitSlices |
| Dose calculation | Sum edep / mass | numpy.sum | — |
| PID | Scatter plot, Fisher discriminant | `sklearn.lda` (optional) | TPrincipal |
| Convergence test | R, VOV, FOM, SHIFT | numpy | `G4ConvergenceTester` |
