---
name: geant4-analyzer
description: >
  Use when the user wants to analyze Geant4 simulation results, generate analysis
  reports, validate against theoretical models or experimental data, compute
  detector properties (energy/time resolution, dead time, thresholds, crosstalk),
  analyze energy spectra and characteristic peaks (photopeak, Compton, escape
  peaks), evaluate detection efficiency, assess background and shielding, perform
  timing and coincidence analysis, reconstruct imaging/positioning, evaluate
  radiation damage, verify efficiency corrections, conduct parameter scans, or
  develop particle identification algorithms.
  Triggers on "analyze results", "analysis report", "energy spectrum", "efficiency",
  "background shielding", "timing coincidence", "imaging positioning",
  "radiation damage", "parameter scan", "particle ID", "validate experimental",
  "Compton", "photopeak", "energy resolution", "time resolution", "dead time",
  "calibration", "能谱", "能量分辨率", "探测效率", "本底", "符合".
metadata:
  pattern: pipeline
  steps: "9"
---

# Geant4 Analyzer

Analyze Geant4 simulation output with external scripts. Covers the full
analysis chain: requirement gathering → analysis type selection → language
choice → script generation → execution verification → report generation →
theoretical & physical verification.

**Key principle:** Perform simple aggregation (counter, waveform binning,
spectrum histogram) inside Geant4 via `geant4-data-dump` skill first, then
do complex analysis (peak fitting, efficiency curves, PID algorithms) in
external scripts. This skill handles the external analysis.

**Every report must compare simulation results against a simple theoretical
model.** Reports are saved under `reports/` with subdirectories:
`reports/img/` (plots), `reports/dat/` (data), `reports/src/` (code).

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

Execute phases 1–9 in order. At each phase, ask questions, get confirmation,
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
for code patterns. Save the script as `reports/src/analysis.py` (or `.C`).

Output structure:
1. **Data loading** — Read file, extract arrays/columns
2. **Data filtering** — Apply cuts (energy threshold, volume selection)
3. **Theoretical model** — Define the simple theoretical prediction (formula,
   expected values) to compare against
4. **Computation** — Perform the analysis (fitting, efficiency, comparison)
5. **Visualization** — Produce plots with labels, legends, units; save to
   `reports/img/`
6. **Data output** — Save numerical results to `reports/dat/` (CSV, npz)

**Python skeleton:**
```python
import uproot, numpy as np, matplotlib.pyplot as plt
from scipy.optimize import curve_fit

# 1. Load
f = uproot.open("output.root")
arr = f["ntuple_name"].arrays(library="np")

# 2. Filter
mask = arr["edep_MeV"] > 0.1
edep = arr["edep_MeV"][mask]

# 3. Theory: expected value, simple model
# e.g., for gamma energy spectrum: photopeak at E_incident,
# Compton edge at E_incident * 2E_incident / (m_e*c² + 2E_incident)

# 4. Compute & compare
# ... analysis-specific computation ...

# 5. Plot → reports/img/
fig, ax = plt.subplots()
ax.hist(edep, bins=100, histtype="step")
ax.set_xlabel("Energy deposit (MeV)")
ax.set_ylabel("Counts")
fig.savefig("reports/img/spectrum.png", dpi=150)

# 6. Data → reports/dat/
np.savetxt("reports/dat/spectrum.csv", np.column_stack([centers, counts]),
           delimiter=",", header="energy_MeV,counts")
```

**Gate:** User confirms the script content.

### Phase 6 — Run Script & Verify No Errors

**Execute the analysis script.** Do not proceed if it errors.

1. Run the script (e.g., `python reports/src/analysis.py` or `root -l -q reports/src/analysis.C`).
2. Confirm it completes without errors.
3. Verify output files exist under `reports/img/` and `reports/dat/`.

If errors occur, fix the script and re-run. Do not proceed until it runs cleanly.

**Gate:** Script runs successfully with no errors.

### Phase 7 — Generate Report

Load `references/report-template.md`. The report must be **simple, clear,
and meaningful**:

1. **Simulation condition** — which particle, source type, distribution,
   particle attributes (energy, position, direction), simulation parameters
   (n_events, physics list, production cuts, energy cuts, models).
2. **Theoretical model** — the simple theory used for comparison. Formula,
   expected values, assumptions (e.g., Klein-Nishina for Compton, Bethe-Bloch
   for energy loss, Gaussian for resolution).
3. **Results** — comparison of simulation vs. theory. Key numbers, agreement
   or discrepancy. At most 1–2 tables and 1–2 key plots.
4. **Conclusion** — does simulation agree with theory? If not, what differs?

Fill `{{PLACEHOLDER}}` markers from answers gathered in Phases 1–6.
Save the report as `reports/analysis_report.md`.

**Gate:** Report is complete and saved.

### Phase 8 — Theoretical & Physical Verification

**Think twice before concluding.** Critically examine the results:

1. **Is the result correct in theory?** Does the simulated value match the
   theoretical expectation within reasonable tolerance? If a photopeak is
   at 662 keV, is it actually at 662 keV? If Compton edge formula predicts
   478 keV, does the simulation show it there?

2. **Is the output plot physically meaningful?** Do the axis ranges make
   sense? Are peak positions, shapes, and relative heights consistent with
   known physics? Are there artifacts (spikes at zero, no counts where
   counts are expected)?

3. **Is the data physically correct?** Check edge cases: are there negative
   energies? energies above the incident particle energy? timing values
   that are negative or unrealistic?

**If any check fails** (significant discrepancy between simulation and
theory, physically impossible results, suspicious artifacts):
- Load the **`geant4-planer`** skill.
- Review the project systematically:
  - **Detector construction**: are materials, geometry, sensitive volumes
    correct?
  - **Physics list**: appropriate processes registered? correct EM
    constructor? energy cuts too high/low?
  - **Analysis code**: correct column names? correct units? filter logic
    correct?
- Fix the root cause, re-run the simulation, and re-run the analysis.

**Gate:** All verification checks pass — results are physically sound.

### Phase 9 — User Validation & Iteration

Present the verified report to the user. Ask:

1. "The analysis and verification are complete. Would you like to review
   the report?"
2. "Would you like to add another analysis type, adjust parameters, or
   regenerate any phase?"

Loop back to the relevant phase if revisions are needed.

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
| `geant4-planer` | Phase 8: theoretical/physical verification fails — review detector, physics, or analysis |
| `plot-style` | Phase 5/7: apply publication-quality plotting conventions to analysis plots |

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
