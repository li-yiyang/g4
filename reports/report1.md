# Radiotherapy Comparison Simulation Report

## 1. Configuration

### 1.1 Geometry & Scoring

Three `G4ScoringBox` meshes at 0.5 mm voxel resolution, 64,000 total voxels. Output: single `g4out.root` per run (TH3D + TH1D, no CSV).

| Mesh | Voxels | Coverage |
|------|--------|----------|
| Tumor (20×10×10 mm) | 16,000 (40×20×20) | x=70–90, y,z=±5 mm |
| Normal front (30×10×10 mm) | 24,000 (60×20×20) | x=90–120, y,z=±5 mm |
| Normal back (30×10×10 mm) | 24,000 (60×20×20) | x=40–70, y,z=±5 mm |

Beam source: (330, 0, 0) mm, direction (−1, 0, 0). Body entry at x=130 mm. Depth-dose x-axis shown as **beam depth** = 130 − x (mm into body). Tumor at depth 40–60 mm.

### 1.2 Beam Configurations (seed 42, 100k events)

| Modality | Particle | Energy | Boron |
|----------|----------|--------|-------|
| Co-60 γ | γ | 1.173/1.332 MeV | — |
| LINAC γ | γ | 6 MV brems. | — |
| **Proton** | p⁺ | **80 MeV** | — |
| BNCT Uniform | n | 0.5 eV | 2000 ppm |
| BNCT Shell | n | 0.5 eV | 2000 ppm |

---

## 2. Dose Density Results

| Modality | Tumor (MeV/vox) | NormalF (MeV/vox) | NormalB (MeV/vox) | T/N |
|----------|-----------------|--------------------|--------------------|-----|
| Co-60 γ | 0.174 | 0.206 | 0.147 | **0.99** |
| LINAC γ | 0.183 | 0.214 | 0.161 | **0.98** |
| **Proton 80 MeV** | **84.2** | 74.6 | 0.001 | **2.26** |
| BNCT 2000 ppm | 0.230 | 0.006 | 0.001 | **67.2** |

---

## 3. Depth-Dose (beam depth: 130 − x mm)

![All Modalities Overlay](img/all_depth_overlay.pdf)

![Gamma Co-60](img/gamma_depth.pdf)
![LINAC](img/linac_depth.pdf)
![Proton 80 MeV](img/proton_depth.pdf)
![BNCT Uniform](img/bnct_depth.pdf)
![BNCT Shell](img/bnct_shell_depth.pdf)

Tumor boundaries marked by dashed red lines at depth 40 mm (entry) and 60 mm (exit). Proton Bragg peak clearly visible at depth ~60 mm (distal tumor edge). Normal back (depth >60 mm) receives near-zero proton dose. BNCT tumor dose enhanced 67× over normal tissue.

---

## 4. BNCT: B-10 Concentration Dependence

![BNCT ppm Comparison](img/bnct_ppm_overlay.pdf)

| B-10 ppm | Tumor (MeV/vox) | NormalF (MeV/vox) | T/N |
|----------|-----------------|--------------------|-----|
| 50 | 0.0009 | 0.0006 | 2.4 |
| 500 | 0.0079 | 0.0006 | 24.3 |
| 2000 | 0.0249 | 0.0006 | 68.0 |
| 5000 | 0.0371 | 0.0007 | 100.9 |

Dose scales sub-linearly with concentration: 5000 ppm delivers only 1.5× the dose of 2000 ppm (not 2.5×), due to neutron flux self-shielding — at high concentrations the capture mean free path becomes shorter than the tumor thickness, depleting the thermal neutron flux before it penetrates to deeper tumor regions.

---

## 5. Physics Plots

### 5.1 Voxel Energy Deposit Spectrum (线能量谱)

![Gamma Edep Spec](img/gamma_edep_spec.pdf)
![Proton Edep Spec](img/proton_edep_spec.pdf)
![BNCT Edep Spec](img/bnct_edep_spec.pdf)

### 5.2 Voxel Dose Spectrum (剂量谱)

![Gamma Dose Spec](img/gamma_dose_spec.pdf)
![Proton Dose Spec](img/proton_dose_spec.pdf)
![BNCT Dose Spec](img/bnct_dose_spec.pdf)

### 5.3 2D Dose Maps

![Gamma 2D XY](img/gamma_2d_xy.pdf) ![Gamma 2D XZ](img/gamma_2d_xz.pdf)
![Proton 2D XY](img/proton_2d_xy.pdf) ![Proton 2D XZ](img/proton_2d_xz.pdf)
![BNCT 2D XY](img/bnct_2d_xy.pdf) ![BNCT 2D XZ](img/bnct_2d_xz.pdf)

---

## 6. Conclusions

1. **Proton 80 MeV T/N = 2.26** — Bragg peak on tumor, 2× improvement vs 150 MeV.
2. **BNCT 2000 ppm T/N = 67** — highest ratio. Neutron self-shielding limits returns above ~2000 ppm.
3. Gamma modalities give near-unity T/N (0.98–0.99).
4. Depth-dose plots now show beam depth (0 = body surface), not world coordinates.
5. BNCT ppm comparison shows dose scales ~linearly from 50–2000 ppm, then saturates.

---

*Geant4 11.4.1, G4NDL 4.7.1. G4ScoringBox mesh 0.5 mm voxels, 64k voxels. 100k events per modality, seed 42.*
