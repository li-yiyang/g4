# Analysis Recipes

Each recipe covers one analysis task. Pick the recipe matching the user's
Phase 1 selection. All recipes assume data is already available in ROOT,
CSV, or HDF5 format from `geant4-data-dump` skill output.

Code is shown in **Python** (primary) and **ROOT C++** (alternative).

---

## Recipe 1: Experimental Validation

**Use when:** Comparing simulation spectrum to experimental data.

**Required data columns:** `edep_MeV` or `energy_MeV` (per-event or per-hit).

### Python

```python
import uproot, numpy as np, matplotlib.pyplot as plt
from scipy.optimize import curve_fit

# Load simulation data
f = uproot.open("output.root")
arr = f["hits"].arrays(library="np")
edep_sim = arr["edep_MeV"]

# Load experimental data (assume CSV: energy,counts,error)
exp = np.loadtxt("experiment.csv", delimiter=",", skiprows=1)
exp_energy = exp[:, 0]
exp_counts = exp[:, 1]
exp_errors = exp[:, 2]

# Histogram simulation data (match experimental binning)
bins = np.linspace(exp_energy.min(), exp_energy.max(), len(exp_energy) + 1)
sim_hist, _ = np.histogram(edep_sim, bins=bins)

# Normalize to same area
sim_hist = sim_hist * exp_counts.sum() / sim_hist.sum()

# Compute chi2
mask = exp_errors > 0
chi2 = np.sum(((sim_hist[mask] - exp_counts[mask]) / exp_errors[mask]) ** 2)
ndof = len(exp_energy[mask]) - 1
print(f"chi2/ndof = {chi2:.2f}/{ndof} = {chi2/ndof:.2f}")

# Plot overlay
fig, ax = plt.subplots()
ax.errorbar(exp_energy, exp_counts, yerr=exp_errors, fmt="k.", label="Experiment")
ax.step(bins[:-1], sim_hist, where="post", label="Simulation")
ax.set_xlabel("Energy (MeV)")
ax.set_ylabel("Counts")
ax.legend()
fig.savefig("validation.png", dpi=150)
```

### ROOT C++

```cpp
void validation() {
    TFile fsim("output.root");
    TNtuple* nt = (TNtuple*)fsim.Get("hits");

    TFile fexp("experiment.root");
    TGraphErrors* gr = (TGraphErrors*)fexp.Get("exp_data");

    TH1D* hsim = new TH1D("hsim","",200,0,10);
    nt->Draw("edep_MeV>>hsim");

    // Normalize
    double norm = gr->GetN() / hsim->Integral();
    hsim->Scale(norm);

    // Chi2
    double chi2 = 0; int ndof = 0;
    for (int i = 0; i < gr->GetN(); i++) {
        double x, y; gr->GetPoint(i, x, y);
        double ey = gr->GetErrorY(i);
        int bin = hsim->FindBin(x);
        double simval = hsim->GetBinContent(bin);
        chi2 += pow((simval - y) / ey, 2);
        ndof++;
    }
    ndof--; // one parameter (normalization)
    printf("chi2/ndof = %.2f/%d = %.2f\n", chi2, ndof, chi2/ndof);

    TCanvas* c = new TCanvas("c", "", 800, 600);
    gr->Draw("AP");
    hsim->SetLineColor(kRed);
    hsim->Draw("SAME HIST");
    c->SaveAs("validation.png");
}
```

---

## Recipe 2: Detector Properties (Energy Resolution, Time Resolution, Dead Time)

**Use when:** Extracting detector intrinsic resolution, Gaussian smearing,
timing resolution, threshold effects, or crosstalk.

**Required data:** `edep_MeV` (per-event), `time_ns` (per-hit).

### Energy Resolution (Photopeak Fit)

```python
def gaussian(x, A, mu, sigma, B):
    return A * np.exp(-(x - mu)**2 / (2 * sigma**2)) + B

# Fit photopeak
bins = np.linspace(0, 10, 200)
counts, edges = np.histogram(edep_sim, bins=bins)
centers = (edges[:-1] + edges[1:]) / 2

# Select peak region (user-adjustable)
peak_mask = (centers > 0.4) & (centers < 0.8)
popt, pcov = curve_fit(gaussian, centers[peak_mask], counts[peak_mask],
                       p0=[max(counts[peak_mask]), 0.662, 0.02, 0])

mu, sigma = popt[1], popt[2]
resolution = sigma / mu * 100  # percent

print(f"Peak position: {mu:.4f} MeV")
print(f"Energy resolution (FWHM): {sigma * 2.355:.4f} MeV ({resolution:.2f}%)")

# Plot
plt.figure()
plt.stairs(counts, edges, fill=False, label="Simulation")
x_fit = np.linspace(centers[peak_mask][0], centers[peak_mask][-1], 200)
plt.plot(x_fit, gaussian(x_fit, *popt), "r--", label=f"Gauss fit (σ={sigma:.3f})")
plt.xlabel("Energy (MeV)")
plt.legend()
plt.savefig("energy_resolution.png")
```

### Time Resolution

```python
# For time resolution, histogram hit time differences (e.g., between two detectors)
# Required: two timing columns from coincidence events
t1 = arr["time_detA_ns"]
t2 = arr["time_detB_ns"]
dt = t2 - t1

sigma_t = np.std(dt)
fwhm_t = sigma_t * 2.355
print(f"Time resolution: σ = {sigma_t:.3f} ns, FWHM = {fwhm_t:.3f} ns")

plt.figure()
plt.hist(dt, bins=100, histtype="step")
plt.axvline(np.mean(dt), color="r", linestyle="--")
plt.xlabel("Time difference (ns)")
plt.ylabel("Counts")
plt.savefig("time_resolution.png")
```

### Dead Time / Threshold Scan

```python
# Scan threshold and count events above it
thresholds = np.linspace(0, 0.5, 50)
counts_above = []

for thresh in thresholds:
    n_above = np.sum(edep_sim > thresh)
    counts_above.append(n_above)

total_events = len(edep_sim)

plt.figure()
plt.plot(thresholds, np.array(counts_above) / total_events * 100)
plt.xlabel("Energy threshold (MeV)")
plt.ylabel("Trigger efficiency (%)")
plt.grid(True)
plt.savefig("threshold_scan.png")
```

---

## Recipe 3: Energy Spectrum & Characteristic Peaks

**Use when:** Analyzing full energy spectrum — photopeak, Compton edge,
Compton plateau, escape peaks (single/double), X-ray peaks, backscatter peak.

**Required data:** `edep_MeV` (per-event or per-hit aggregated).

### Full Spectrum with Peak Annotation

```python
def compton_edge(energy_incident):
    """Compton edge energy for incident photon."""
    me = 0.511  # MeV
    return energy_incident * (2 * energy_incident) / (me + 2 * energy_incident)

def compton_continuum(x, incident_energy):
    """Klein-Nishina differential cross section (approximate shape)."""
    epsilon = x / incident_energy
    valid = (epsilon > 0) & (epsilon < incident_energy)
    result = np.zeros_like(x)
    result[valid] = 1 / epsilon[valid] + epsilon[valid]
    return result

incident_energy = 0.662  # 137-Cs

# Plot full spectrum with annotations
fig, ax = plt.subplots(figsize=(10, 6))

bins = np.linspace(0, 0.8, 400)
ax.hist(edep_sim, bins=bins, histtype="step", color="k", linewidth=1.5)

# Annotate features
ax.axvline(incident_energy, color="r", linestyle="--",
           label=f"Photopeak ({incident_energy} MeV)")
ax.axvline(compton_edge(incident_energy), color="b", linestyle=":",
           label=f"Compton edge ({compton_edge(incident_energy):.3f} MeV)")
ax.axvline(0.511, color="g", linestyle="-.", alpha=0.5,
           label="511 keV (annihilation)")

# Escape peaks (for HPGe detectors)
if incident_energy > 1.022:
    ax.axvline(incident_energy - 0.511, color="orange", linestyle=":",
               alpha=0.5, label="Single escape")
    ax.axvline(incident_energy - 1.022, color="orange", linestyle=":",
               alpha=0.5, label="Double escape")

ax.set_xlabel("Energy deposit (MeV)")
ax.set_ylabel("Counts")
ax.set_yscale("log")
ax.legend()
ax.set_title(f"Energy Spectrum ({incident_energy} MeV gamma)")
fig.savefig("energy_spectrum.png", dpi=150)
```

### ROOT C++ with Peak Fit

```cpp
void spectrum_analysis() {
    TFile f("output.root");
    TNtuple* nt = (TNtuple*)f.Get("hits");

    TH1D* h = new TH1D("h", "Energy Spectrum", 400, 0, 0.8);
    nt->Draw("edep_MeV>>h");

    // Fit photopeak region
    TF1* gaus = new TF1("gaus", "gaus", 0.5, 0.8);
    h->Fit(gaus, "RQ");

    double mu = gaus->GetParameter(1);
    double sigma = gaus->GetParameter(2);
    double resolution = sigma / mu * 100;
    printf("Resolution: %.2f %% FWHM\n", resolution * 2.355);

    TCanvas* c = new TCanvas("c", "", 1000, 600);
    h->Draw("HIST");
    gaus->Draw("SAME");

    // Mark Compton edge
    double ec = 0.662 * (2 * 0.662) / (0.511 + 2 * 0.662);
    TLine* l = new TLine(ec, 0, ec, h->GetMaximum());
    l->SetLineColor(kBlue); l->SetLineStyle(2); l->Draw();

    c->SetLogy();
    c->SaveAs("spectrum.png");
}
```

---

## Recipe 4: Detection Efficiency

**Use when:** Computing intrinsic, absolute, or geometric efficiency
as a function of energy.

**Required data:** `edep_MeV` (per-event), total events fired (`n_events`).

### Efficiency vs. Energy (Single Energy)

```python
n_incident = 10000  # from simulation config
threshold = 0.01  # MeV, above noise

n_detected = np.sum(edep_sim > threshold)
efficiency = n_detected / n_incident
uncertainty = np.sqrt(efficiency * (1 - efficiency) / n_incident)

print(f"Intrinsic efficiency: {efficiency:.4f} ± {uncertainty:.4f}")
```

### Efficiency Curve vs. Energy (Multiple Runs)

```python
# For multi-energy scans, collect results from multiple output files
energies = [0.1, 0.2, 0.356, 0.511, 0.662, 1.173, 1.333]  # MeV
files = [f"run_{e:.3f}MeV.root" for e in energies]

efficiencies = []
efficiency_errors = []

for i, energy in enumerate(energies):
    f = uproot.open(files[i])
    arr = f["hits"].arrays(library="np")
    n_incident = 10000
    n_detected = np.sum(arr["edep_MeV"] > 0.01)
    eff = n_detected / n_incident
    eff_err = np.sqrt(eff * (1 - eff) / n_incident)
    efficiencies.append(eff)
    efficiency_errors.append(eff_err)

# Plot efficiency curve
fig, ax = plt.subplots()
ax.errorbar(energies, efficiencies, yerr=efficiency_errors,
            fmt="o-", capsize=3)
ax.set_xlabel("Incident energy (MeV)")
ax.set_ylabel("Detection efficiency")
ax.set_xscale("log")
ax.grid(True, alpha=0.3)
ax.set_ylim(0, None)
fig.savefig("efficiency_curve.png", dpi=150)
```

### Angular Efficiency

```python
# Requires data with incident angle theta (from generator config)
# If per-event theta is stored:
theta = arr["theta_deg"]
edep = arr["edep_MeV"]

theta_bins = np.linspace(0, 90, 19)
eff_vs_theta = []

for i in range(len(theta_bins) - 1):
    mask = (theta >= theta_bins[i]) & (theta < theta_bins[i+1])
    if mask.sum() > 0:
        eff_vs_theta.append(np.sum(edep[mask] > 0.01) / mask.sum())
    else:
        eff_vs_theta.append(0)

plt.figure()
plt.plot(theta_bins[:-1] + 2.5, eff_vs_theta, "o-")
plt.xlabel("Incident angle (deg)")
plt.ylabel("Efficiency")
plt.grid(True)
plt.savefig("angular_efficiency.png")
```

---

## Recipe 5: Background & Shielding Evaluation

**Use when:** Comparing environmental background spectra with/without
shielding, identifying gamma lines from natural radioactivity.

**Required data:** `edep_MeV` (per-event), separate runs for with/without
shielding, or source ID tags.

### Attenuation Factor Extraction

```python
f_no_shield = uproot.open("no_shield.root")
f_shield = uproot.open("with_shield.root")

edep_ns = f_no_shield["hits"].arrays(library="np")["edep_MeV"]
edep_ws = f_shield["hits"].arrays(library="np")["edep_MeV"]

# Compare histograms
bins = np.linspace(0, 3, 300)
hist_ns, _ = np.histogram(edep_ns, bins=bins)
hist_ws, _ = np.histogram(edep_ws, bins=bins)

# Attenuation factor per bin
with np.errstate(divide="ignore", invalid="ignore"):
    attenuation = np.where(hist_ns > 0, hist_ws / hist_ns, 0)

# Fit attenuation at specific peak energy
peak_energy = 0.662
peak_bin = np.argmin(np.abs(bins[:-1] - peak_energy))
i0 = hist_ns[peak_bin]
i = hist_ws[peak_bin]

if i0 > 0 and i > 0:
    thickness = 5.0  # cm, user-provided
    mu = -np.log(i / i0) / thickness
    print(f"Linear attenuation coefficient at {peak_energy} MeV: {mu:.4f} cm^-1")

# Overlay plot
fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(8, 8), sharex=True)

ax1.step(bins[:-1], hist_ns, label="No shielding")
ax1.step(bins[:-1], hist_ws, label="With shielding")
ax1.set_yscale("log")
ax1.set_ylabel("Counts")
ax1.legend()

ax2.step(bins[:-1], attenuation, color="k")
ax2.set_xlabel("Energy (MeV)")
ax2.set_ylabel("Transmission (I/I₀)")
ax2.axhline(1.0, color="r", linestyle="--", alpha=0.3)
ax2.set_ylim(0, 1.2)
fig.savefig("shielding_comparison.png", dpi=150)
```

### Gamma Line Identification

```python
# Known background lines (MeV): ²³²Th chain, ⁴⁰K, etc.
background_lines = {
    0.239: "²¹²Pb",
    0.295: "²¹⁴Pb",
    0.352: "²¹⁴Pb",
    0.511: "Annihilation",
    0.583: "²⁰⁸Tl",
    0.609: "²¹⁴Bi",
    0.911: "²²⁸Ac",
    0.969: "²²⁸Ac",
    1.461: "⁴⁰K",
    1.764: "²¹⁴Bi",
    2.204: "²¹⁴Bi",
    2.614: "²⁰⁸Tl",
}

# Search for peaks in spectrum
from scipy.signal import find_peaks

bins = np.linspace(0, 3, 600)
counts, _ = np.histogram(edep_sim, bins=bins)
centers = (bins[:-1] + bins[1:]) / 2

peaks, props = find_peaks(counts, prominence=max(counts)*0.01, width=3)

fig, ax = plt.subplots(figsize=(12, 6))
ax.step(centers, counts, where="mid")

for p in peaks:
    ax.annotate(f"{centers[p]:.3f}", xy=(centers[p], counts[p]),
                xytext=(0, 10), textcoords="offset points", ha="center",
                fontsize=7, rotation=90)
    # Match to known lines
    for bline, isotope in background_lines.items():
        if abs(centers[p] - bline) < 0.03:
            ax.axvline(bline, color="r", linestyle=":", alpha=0.5)
            ax.text(bline, counts[p], f"  {isotope}", fontsize=6, rotation=90)

ax.set_xlabel("Energy (MeV)")
ax.set_ylabel("Counts")
ax.set_yscale("log")
fig.savefig("background_lines.png", dpi=150)
```

---

## Recipe 6: Timing & Coincidence Analysis

**Use when:** Time-of-flight measurement, coincidence/anti-coincidence
analysis, positron annihilation lifetime, cosmic-ray veto.

**Required data:** `event_id`, `volume_name`, `time_ns` (per-hit); or
per-event `first_hit_time`, `last_hit_time`.

### Time-of-Flight Spectrum

```python
# Two detector configuration: need hit times from DetA and DetB
det_a_times = arr[arr["volume_name"] == "DetectorA"]["time_ns"]
det_b_times = arr[arr["volume_name"] == "DetectorB"]["time_ns"]

# If per-event data:
tof = arr["hit_time_B_ns"] - arr["hit_time_A_ns"]

plt.figure()
plt.hist(tof, bins=100, histtype="step")
plt.xlabel("Time of flight (ns)")
plt.ylabel("Counts")
plt.savefig("tof_spectrum.png")
```

### Coincidence Analysis

```python
# Per-event flags: did detectors A and B both fire?
mask_a = arr["edep_detA_MeV"] > 0.01
mask_b = arr["edep_detB_MeV"] > 0.01

n_coinc = np.sum(mask_a & mask_b)
n_single_a = np.sum(mask_a & ~mask_b)
n_single_b = np.sum(~mask_a & mask_b)
n_none = np.sum(~mask_a & ~mask_b)
n_total = len(arr)

print(f"Total events: {n_total}")
print(f"Coinidence (A & B): {n_coinc} ({n_coinc/n_total*100:.1f}%)")
print(f"Only A: {n_single_a} ({n_single_a/n_total*100:.1f}%)")
print(f"Only B: {n_single_b} ({n_single_b/n_total*100:.1f}%)")
print(f"Neither: {n_none} ({n_none/n_total*100:.1f}%)")

# Coincidence time window scan
dt_max = 100  # ns
windows = np.linspace(0, dt_max, 101)
coinc_vs_window = []

for w in windows:
    n = np.sum((mask_a & mask_b) & (abs(arr["time_detA_ns"] - arr["time_detB_ns"]) < w))
    coinc_vs_window.append(n)

plt.figure()
plt.plot(windows, coinc_vs_window)
plt.xlabel("Coincidence time window (ns)")
plt.ylabel("Coincidence count")
plt.grid(True)
plt.savefig("coincidence_window.png")
```

---

## Recipe 7: Imaging & Positioning Performance

**Use when:** Evaluating spatial resolution of pixel detectors, Compton
cameras, PET detectors; point spread function; 3D position reconstruction.

**Required data:** `x_mm`, `y_mm`, `z_mm`, `edep_MeV` (per-hit);
`x_true`, `y_true`, `z_true` (MC truth, per-event).

### Position Reconstruction by Center-of-Gravity

```python
# Group hits by event_id, compute weighted-average position
import awkward as ak

events = ak.from_parquet("hits.parquet")  # or from uproot

x = events["x_mm"]
y = events["y_mm"]
z = events["z_mm"]
edep = events["edep_MeV"]

# CoG per event
x_cog = ak.sum(x * edep, axis=1) / ak.sum(edep, axis=1)
y_cog = ak.sum(y * edep, axis=1) / ak.sum(edep, axis=1)

# If MC truth available:
x_true = events["x_primary_mm"][:, 0]
y_true = events["y_primary_mm"][:, 0]

dx = ak.to_numpy(x_cog - x_true)
dy = ak.to_numpy(y_cog - y_true)

# Spatial resolution
sigma_x = np.std(dx)
sigma_y = np.std(dy)
print(f"Spatial resolution X: {sigma_x:.3f} mm")
print(f"Spatial resolution Y: {sigma_y:.3f} mm")
print(f"Spatial resolution (2D): {np.sqrt(sigma_x**2 + sigma_y**2):.3f} mm")

# Position error distribution
fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(12, 5))

ax1.hist(dx, bins=50, histtype="step")
ax1.set_xlabel("Δx (mm)")
ax1.axvline(0, color="r", linestyle="--")

ax2.hist2d(dx, dy, bins=50)
ax2.set_xlabel("Δx (mm)")
ax2.set_ylabel("Δy (mm)")
ax2.axhline(0, color="white", linestyle="--")
ax2.axvline(0, color="white", linestyle="--")

fig.savefig("position_resolution.png", dpi=150)
```

### Point Spread Function (PSF)

```python
# Radial error distribution
dr = np.sqrt(dx**2 + dy**2)

plt.figure()
plt.hist(dr, bins=50, histtype="step", cumulative=True, density=True,
         label="Cumulative")
plt.hist(dr, bins=50, histtype="step", density=True, alpha=0.5,
         label="Differential")

# Mark 68% containment radius
r68 = np.quantile(dr, 0.68)
plt.axvline(r68, color="r", linestyle="--", label=f"PSF (68%): {r68:.3f} mm")

plt.xlabel("Radial error (mm)")
plt.ylabel("Normalized counts")
plt.legend()
plt.savefig("psf.png", dpi=150)
```

---

## Recipe 8: Radiation Damage Assessment

**Use when:** Computing total ionizing dose (TID), non-ionizing energy loss
(NIEL), displacement damage, or fluence vs. depth.

**Required data:** `edep_MeV` (per-step or per-volume), `volume_name`,
`mass_kg` (volume mass, from detector construction).

### TID Calculation

```python
# Per-step energy deposit in a specific volume
volume_mask = arr["volume_name"] == "Sensor"
edep_sensor = arr[volume_mask]["edep_MeV"]
edep_total = np.sum(edep_sensor)  # MeV

# Total ionizing dose (TID) in Gy
mass_kg = 0.001  # 1 gram sensor, user-provided
edep_joules = edep_total * 1.602e-13  # MeV to Joules
tid = edep_joules / mass_kg  # Gy
print(f"TID: {tid:.3e} Gy")
print(f"TID per event: {tid / len(arr):.3e} Gy/event")
```

### Dose Profile vs. Depth

```python
# Dose as a function of depth (z)
z = arr[volume_mask]["x_mm"]
edep = arr[volume_mask]["edep_MeV"]

z_bins = np.linspace(z.min(), z.max(), 50)
z_centers = (z_bins[:-1] + z_bins[1:]) / 2

dose_vs_z = []
for i in range(len(z_bins) - 1):
    mask = (z >= z_bins[i]) & (z < z_bins[i+1])
    dose_vs_z.append(np.sum(edep[mask]) * 1.602e-13 / (mass_kg / 50))

plt.figure()
plt.plot(z_centers, dose_vs_z, "o-")
plt.xlabel("Depth (mm)")
plt.ylabel("Dose (Gy)")
plt.grid(True)
plt.savefig("dose_profile.png", dpi=150)
```

### Fluence Calculation

```python
# Number of particles crossing a surface per unit area
# Requires per-step track data with position and direction
surface_area_mm2 = 100  # user-provided
fluence = len(arr) / surface_area_mm2  # particles/mm²
print(f"Fluence: {fluence:.3e} particles/mm²")
```

---

## Recipe 9: Efficiency Correction Verification

**Use when:** Validating coincidence summing correction, self-absorption
correction, or geometry correction methods.

**Required data:** MC truth (no detector effects) and realistic simulation
with corrections applied.

### Coincidence Summing Correction

```python
f_truth = uproot.open("truth_no_summing.root")
f_real  = uproot.open("realistic_summing.root")

edep_truth = f_truth["hits"].arrays(library="np")["edep_MeV"]
edep_real  = f_real["hits"].arrays(library="np")["edep_MeV"]

# Efficiency without summing (truth) vs. with summing effects
threshold = 0.01
eff_truth = np.sum(edep_truth > threshold) / len(edep_truth)
eff_real  = np.sum(edep_real > threshold) / len(edep_real)

correction_factor = eff_truth / eff_real
print(f"True efficiency: {eff_truth:.4f}")
print(f"Measured efficiency (with summing): {eff_real:.4f}")
print(f"Coincidence summing correction factor: {correction_factor:.4f}")
```

### Self-Absorption Correction

```python
# Compare spectra with and without self-absorption
bins = np.linspace(0, 1, 200)
hist_no_abs, _ = np.histogram(edep_no_abs, bins=bins)
hist_abs, _ = np.histogram(edep_abs, bins=bins)

with np.errstate(divide="ignore", invalid="ignore"):
    correction = np.where(hist_abs > 0, hist_no_abs / hist_abs, 1.0)

# Plot correction factor vs. energy
centers = (bins[:-1] + bins[1:]) / 2
plt.figure()
plt.plot(centers, correction)
plt.xlabel("Energy (MeV)")
plt.ylabel("Self-absorption correction factor")
plt.axhline(1.0, color="r", linestyle="--")
plt.ylim(0.5, None)
plt.grid(True)
plt.savefig("self_absorption_correction.png")
```

---

## Recipe 10: Parameter Scan & Particle Identification

**Use when:** Optimizing detector parameters (thickness, pixel size),
developing PID algorithms (pulse shape discrimination, ToF), or comparing
detector configurations.

**Required data:** Multi-run output with parameter variations stored,
per-event energy + time + pulse shape (if waveform data).

### Multi-File Parameter Scan

```python
# Scan detector thickness
thicknesses = [1, 2, 5, 10, 20, 50]  # mm
files = [f"scan_{t}mm.root" for t in thicknesses]

results = {"thickness_mm": [], "efficiency": [], "resolution": []}

for t, fname in zip(thicknesses, files):
    f = uproot.open(fname)
    arr = f["hits"].arrays(library="np")["edep_MeV"]

    eff = np.sum(arr > 0.01) / 10000
    sigma = np.std(arr[arr > 0.01]) / np.mean(arr[arr > 0.01]) * 100

    results["thickness_mm"].append(t)
    results["efficiency"].append(eff)
    results["resolution"].append(sigma)

# Plot parameter scan
fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(12, 5))

ax1.plot(results["thickness_mm"], results["efficiency"], "o-")
ax1.set_xlabel("Detector thickness (mm)")
ax1.set_ylabel("Efficiency")

ax2.plot(results["thickness_mm"], results["resolution"], "s-", color="r")
ax2.set_xlabel("Detector thickness (mm)")
ax2.set_ylabel("Energy resolution (%)")

fig.tight_layout()
fig.savefig("parameter_scan.png", dpi=150)
```

### Particle Identification (PID)

```python
# PID via energy vs. time-of-flight scatter plot
energy = arr["edep_MeV"]
tof = arr["tof_ns"]

plt.figure(figsize=(8, 6))
plt.scatter(tof, energy, s=1, alpha=0.5, c="k")
plt.xlabel("Time of flight (ns)")
plt.ylabel("Energy deposit (MeV)")
plt.yscale("log")
plt.grid(True, alpha=0.3)
plt.savefig("pid_scatter.png", dpi=150)

# PID via pulse shape discrimination (if waveform data)
# Compute tail-to-total ratio
tail_start = 50  # sample index for start of "tail"
total = arr["waveform_integral"]
tail = np.sum(arr[:, tail_start:], axis=1)  # if waveform stored as 2D array

ttr = tail / total  # tail-to-total ratio

plt.figure()
plt.hist2d(energy, ttr, bins=100, cmap="inferno", cmin=1)
plt.xlabel("Energy deposit (MeV)")
plt.ylabel("Tail-to-total ratio")
plt.colorbar(label="Counts")
plt.savefig("psd_pid.png", dpi=150)
```

### ROC Curve for Binary PID

```python
# For binary PID classifier: compute ROC curve
# Assume score column discriminates particle types
score = arr["pid_score"]  # 0-1, higher = more likely particle A
true_label = arr["particle_type"]  # 0 or 1

thresholds = np.linspace(0, 1, 200)
tprs, fprs = [], []

for thresh in thresholds:
    pred_a = score > thresh
    tp = np.sum(pred_a & (true_label == 1))
    fp = np.sum(pred_a & (true_label == 0))
    tn = np.sum(~pred_a & (true_label == 0))
    fn = np.sum(~pred_a & (true_label == 1))

    tpr = tp / (tp + fn) if (tp + fn) > 0 else 0
    fpr = fp / (fp + tn) if (fp + tn) > 0 else 0
    tprs.append(tpr)
    fprs.append(fpr)

plt.figure()
plt.plot(fprs, tprs, "b-")
plt.plot([0, 1], [0, 1], "k--", alpha=0.3)
plt.xlabel("False positive rate")
plt.ylabel("True positive rate")
plt.title("PID ROC Curve")
plt.grid(True, alpha=0.3)
plt.savefig("pid_roc.png", dpi=150)
```

---

## Convergence Testing (All Recipes)

For any quantitative result, include B1Con-style convergence checks:

```python
def convergence_test(values, label="score"):
    """Compute convergence statistics for an array of per-event values."""
    n = len(values)
    if n < 2:
        return {}

    cumulative_mean = np.cumsum(values) / np.arange(1, n + 1)

    # Last half stability check
    half = n // 2
    mean_last = cumulative_mean[-1]
    mean_prev = cumulative_mean[half]

    # Standard deviation
    sd = np.std(values)
    r = sd / (mean_last * np.sqrt(n)) if mean_last != 0 else np.inf

    # VOV: variance of variance in blocks
    n_blocks = min(10, n // 10)
    block_size = n // n_blocks
    block_vars = []
    for i in range(n_blocks):
        block = values[i * block_size:(i + 1) * block_size]
        if len(block) > 1:
            block_vars.append(np.var(block))
    vov = np.std(block_vars) / np.mean(block_vars) if np.mean(block_vars) > 0 else np.inf

    # FOM (Figure of Merit): 1 / (R² × T), T ≈ n (proxy)
    fom = 1 / (r * r * n) if r > 0 else np.inf

    print(f"Convergence Test — {label}")
    print(f"  N = {n}")
    print(f"  Mean = {mean_last:.6e}")
    print(f"  SD   = {sd:.6e}")
    print(f"  R    = {r:.6f} {'PASS' if r < 0.1 else 'FAIL'}")
    print(f"  VOV  = {vov:.6f}")
    print(f"  FOM  = {fom:.2f}")
    print(f"  Mean shift (last half): {abs(mean_last - mean_prev) / sd:.6f}")

    # Plot cumulative mean
    fig, ax = plt.subplots()
    ax.plot(cumulative_mean)
    ax.axhline(mean_last, color="r", linestyle="--")
    ax.set_xlabel("Event")
    ax.set_ylabel(f"Cumulative mean ({label})")
    ax.grid(True, alpha=0.3)
    fig.savefig(f"convergence_{label}.png", dpi=150)
    plt.close()

    return {"mean": mean_last, "sd": sd, "R": r, "VOV": vov, "FOM": fom}

# Usage
edep_vals = arr["edep_MeV"]
convergence_test(edep_vals, "edep")
```
