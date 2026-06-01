# Analysis Task → Geant4 Example Map

Each analysis task cross-references the most relevant Geant4 examples and
code snippets. Base path: `/Users/ryo/Sources/geant4-11.4.1/examples/`

---

## 1. Experimental Validation

**Goal:** Overlay simulation spectrum with experimental data. Compute chi²
and residuals.

| Example | Path | What to Study |
|---------|------|---------------|
| B4a | `basic/B4/B4a/` | Per-event energy deposit → spectrum to compare |

**Key code (AnaEx01 HistoManager):**
```cpp
// In RunAction::EndOfRunAction — get histogram statistics
auto h1 = analysisManager->GetH1(0);
G4cout << "Mean: " << h1->mean() << " rms: " << h1->rms() << G4endl;
```

---

## 2. Detector Properties

**Goal:** Energy resolution (Gaussian smearing), time resolution, dead time,
thresholds, crosstalk.

| Example | Path | What to Study |
|---------|------|---------------|
| B4a | `basic/B4/B4a/` | Energy spectrum → fit for resolution |
| B4b | `basic/B4/B4b/` | Run-level statistics → RMS as resolution proxy |
| B1Con | `extended/analysis/B1Con/` | Statistical quality (mean, variance, R, VOV) |

**Key code (B4b RunData):**
```cpp
// RunData.hh — accumulate sum and sum² for stddev
G4double fSumEAbs = 0., fSum2EAbs = 0.;
G4int fCountEAbs = 0;

// EndOfRun: mean = sum/n, rms = sqrt((sum2 - sum*sum/n)/(n-1))
```

---

## 3. Energy Spectrum & Characteristic Peaks

**Goal:** Photopeak, Compton plateau, escape peaks, X-ray peaks.

| Example | Path | What to Study |
|---------|------|---------------|
| B4a | `basic/B4/B4a/` | Energy deposit histogram (Eabs, Egap) |
| B4c | `basic/B4/B4c/` | Hit-collection-based per-event energy |
| AnaEx01 | `extended/analysis/AnaEx01/` | Histograms + ntuples for spectrum |

**Key code (AnaEx01 HistoManager::Book):**
```cpp
analysisManager->CreateH1("EAbs", "Edep in absorber (MeV)", 100, 0., 800*MeV);
// Filled in EventAction::EndOfEventAction:
analysisManager->FillH1(0, fEnergyAbs);
```

**Key code (B4a plotNtuple.C):**
```cpp
TNtuple* ntuple = (TNtuple*)f.Get("B4");
ntuple->Draw("Eabs");  // energy spectrum directly from ntuple
```

---

## 4. Detection Efficiency

**Goal:** Intrinsic efficiency, absolute efficiency vs. energy and geometry.

| Example | Path | What to Study |
|---------|------|---------------|
| B4a | `basic/B4/B4a/` | Per-event: did energy deposit occur? (binary gate) |
| B4c | `basic/B4/B4c/` | Hit-collection check for detection |
| B1Con | `extended/analysis/B1Con/` | Efficiency field in convergence output |

**Key code (B1Con output):**
```
EFFICIENCY = 0.601   # fraction of events with a non-zero score
```

---

## 5. Background & Shielding

**Goal:** Environment background simulation, shielding effectiveness,
source identification (e.g., ²³²Th chain).

| Example | Path | What to Study |
|---------|------|---------------|
| B4a/b/c/d | `basic/B4/B4*/` | Baseline energy spectrum with/without shielding volumes |

**Approach:** Run simulation twice — once with shielding, once without.
Compare spectra to compute attenuation factor μ from I = I₀·exp(−μx).

---

## 6. Timing & Coincidence

**Goal:** Time-of-flight, coincidence window optimization, lifetime
spectrum (e.g., positron annihilation PALS).

| Example | Path | What to Study |
|---------|------|---------------|
| B4c | `basic/B4/B4c/` | Per-hit time from `G4VHit` → timing distribution |
| AnaEx01 | `extended/analysis/AnaEx01/` | Ntuple columns for time → coincidence logic in script |

**Key data needed:**
```
event_id, volume_name, edep, global_time
```
Coincidence = same `event_id` with hits in both detectors within time window.

---

## 7. Imaging & Positioning

**Goal:** 3D position reconstruction, spatial resolution, point spread
function. Applications: pixel detectors, Compton cameras, PET.

| Example | Path | What to Study |
|---------|------|---------------|
| B4c | `basic/B4/B4c/` | Per-hit position from `CalorHit` + `CalorimeterSD` |

**Key data needed:**
```
event_id, x, y, z, edep  // per-hit or per-event aggregated
```
Reconstruction: center-of-gravity or maximum-likelihood from hit positions.

---

## 8. Radiation Damage

**Goal:** Cumulative dose (TID), displacement damage (NIEL), lifetime
prediction.

| Example | Path | What to Study |
|---------|------|---------------|
| B4a/b | `basic/B4/B4a/`, `B4b/` | Total energy deposit → dose = E_dep / mass |
| B4d | `basic/B4/B4d/` | Vector accumulable for dose profile vs. depth |

**Key code (B4d RunAction with vector accumulable):**
```cpp
// SteppingAction accumulates dose per depth slice
fEdep[depth_bin] += step->GetTotalEnergyDeposit();
```

---

## 9. Efficiency Corrections

**Goal:** Verification of correction methods: coincidence summing
correction, self-absorption, geometry correction.

| Example | Path | What to Study |
|---------|------|---------------|
| B4a/b | `basic/B4/` | Baseline efficiency from per-event binary detection |

**Approach:** Run MC truth-level (no detector effects) vs. realistic
(with absorption, summing) to derive correction factors as ratio.

---

## 10. Parameter Scan & PID

**Goal:** Optimize detector parameters (thickness, pixel size, voltage),
develop particle identification from pulse shape/ToF/energy.

| Example | Path | What to Study |
|---------|------|---------------|
| AnaEx03 | `extended/analysis/AnaEx03/` | Multi-run with parameter changes, multiple file output |
| B1Con | `extended/analysis/B1Con/` | Convergence test for scan validation |

**Key code (AnaEx03 multi-run macro):**
```
/analysis/openFile e-.root
/run/beamOn 1000
/analysis/write
/analysis/reset
/run/beamOn 1000         # different parameters
/analysis/write
/analysis/closeFile
```

---

## Convergence Testing Reference (B1Con)

`extended/analysis/B1Con/` demonstrates `G4ConvergenceTester` which outputs:

| Statistic | Symbol | Good Convergence |
|-----------|--------|-----------------|
| Mean | μ | Stable over last half of events |
| Relative Error | R | < 0.1 and decreasing as 1/√N |
| Variance of Variance | VOV | Decreasing as 1/√N |
| Figure of Merit | FOM | Stable |
| SHIFT | — | < 0.01 × σ for last N/2 events |

**Output format:**
```
MEAN = 4.81721e-12
  SD = 4.64041e-12
   R = 0.0304622
 VOV = 0.000166754
 FOM = 1238.68
This result passes 6 / 8 Convergence Test.
```

Include convergence statistics in the analysis report for any quantitative
result (efficiency, resolution, dose).
