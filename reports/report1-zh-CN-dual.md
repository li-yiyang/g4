# Radiotherapy Comparison Simulation Report
放疗对比模拟报告

## 1\. Configuration
1\. 配置

### 1.1 Geometry & Scoring
1.1 几何与评分

Three `G4ScoringBox` meshes at 0.5 mm voxel resolution, 64,000 total voxels. Output: single `g4out.root` per run (TH3D + TH1D, no CSV).
三个 `G4ScoringBox` 网格，体素分辨率为 0.5 mm，总计 64,000 个体素。输出：每次运行生成单个 `g4out.root` （TH3D + TH1D，无 CSV）。

| Mesh网格 | Voxels体素 | Coverage覆盖范围 |
| --- | --- | --- |
| Tumor (20×10×10 mm)肿瘤（20×10×10 毫米） | 16,000 (40×20×20)16,000（40×20×20） | x=70–90, y,z=±5 mmx=70–90，y、z=±5 mm |
| Normal front (30×10×10 mm)正常前部（30×10×10 mm） | 24,000 (60×20×20) | x=90–120, y,z=±5 mmx=90–120，y、z=±5 mm |
| Normal back (30×10×10 mm)正常后部（30×10×10 mm） | 24,000 (60×20×20) | x=40–70, y,z=±5 mmx=40–70，y、z=±5 mm |

Beam source: (330, 0, 0) mm, direction (−1, 0, 0). Body entry at x=130 mm. Depth-dose x-axis shown as **beam depth** = 130 − x (mm into body). Tumor at depth 40–60 mm.
束源：(330, 0, 0) mm，方向 (−1, 0, 0)。身体入射点位于 x=130 mm。深度剂量 x 轴显示为束流深度 = 130 − x（进入身体的毫米数）。肿瘤位于深度 40–60 mm。

### 1.2 Beam Configurations (seed 42, 100k events)
1.2 束流配置（种子 42，10 万事件）

| Modality模态 | Particle粒子 | Energy能量 | Boron硼 |
| --- | --- | --- | --- |
| Co-60 γ钴-60 γ射线 | γ | 1.173/1.332 MeV1.173/1.332 兆电子伏特 | — |
| LINAC γ直线加速器 γ射线 | γ | 6 MV brems.6 兆伏特韧致辐射 | — |
| Proton质子 | p⁺ | 80 MeV | — |
| BNCT Uniform | n | 0.5 eV | 2000 ppm |
| BNCT Shell | n | 0.5 eV | 2000 ppm |

* * *

## 2\. Dose Density Results
2\. 剂量密度结果

| Modality模态 | Tumor (MeV/vox)肿瘤 (MeV/体素) | NormalF (MeV/vox)正常组织 (MeV/体素) | NormalB (MeV/vox)正常组织 B（MeV/体素） | T/N |
| --- | --- | --- | --- | --- |
| Co-60 γ钴-60 γ射线 | 0.174 | 0.206 | 0.147 | 0.99 |
| LINAC γ直线加速器γ射线 | 0.183 | 0.214 | 0.161 | 0.98 |
| Proton 80 MeV质子 80 MeV | 84.2 | 74.6 | 0.001 | 2.26 |
| BNCT 2000 ppm | 0.230 | 0.006 | 0.001 | 67.2 |

* * *

## 3\. Depth-Dose (beam depth: 130 − x mm)
3\. 深度-剂量（束流深度：130 − x 毫米）

![All Modalities Overlay](img/all_depth_overlay.pdf)

![Gamma Co-60](img/gamma_depth.pdf) ![LINAC](img/linac_depth.pdf) ![Proton 80 MeV](img/proton_depth.pdf) ![BNCT Uniform](img/bnct_depth.pdf) ![BNCT Shell](img/bnct_shell_depth.pdf)

Tumor boundaries marked by dashed red lines at depth 40 mm (entry) and 60 mm (exit). Proton Bragg peak clearly visible at depth ~60 mm (distal tumor edge). Normal back (depth >60 mm) receives near-zero proton dose. BNCT tumor dose enhanced 67× over normal tissue.
肿瘤边界以红色虚线标示，位于深度 40 毫米（入口）和 60 毫米（出口）处。质子布拉格峰在深度~60 毫米（肿瘤远端边缘）处清晰可见。正常背部（深度>60 毫米）接收到的质子剂量接近零。BNCT 肿瘤剂量较正常组织增强 67 倍。

* * *

## 4\. BNCT: B-10 Concentration Dependence
4\. BNCT：硼-10 浓度依赖性

![BNCT ppm Comparison](img/bnct_ppm_overlay.pdf)

| B-10 ppm | Tumor (MeV/vox)肿瘤 (MeV/体素) | NormalF (MeV/vox)正常组织 (MeV/体素) | T/N |
| --- | --- | --- | --- |
| 50 | 0.0009 | 0.0006 | 2.4 |
| 500 | 0.0079 | 0.0006 | 24.3 |
| 2000 | 0.0249 | 0.0006 | 68.0 |
| 5000 | 0.0371 | 0.0007 | 100.9 |

Dose scales sub-linearly with concentration: 5000 ppm delivers only 1.5× the dose of 2000 ppm (not 2.5×), due to neutron flux self-shielding — at high concentrations the capture mean free path becomes shorter than the tumor thickness, depleting the thermal neutron flux before it penetrates to deeper tumor regions.
剂量随浓度呈亚线性增长：由于中子通量自屏蔽效应，5000 ppm 浓度下的剂量仅为 2000 ppm 时的 1.5 倍（而非 2.5 倍）——高浓度条件下，中子俘获平均自由程会短于肿瘤厚度，导致热中子通量在穿透至肿瘤深层区域前即已耗尽。

* * *

## 5\. Physics Plots
5\. 物理图谱

### 5.1 Voxel Energy Deposit Spectrum (线能量谱)
5.1 体素线能量沉积谱

![Gamma Edep Spec](img/gamma_edep_spec.pdf) ![Proton Edep Spec](img/proton_edep_spec.pdf) ![BNCT Edep Spec](img/bnct_edep_spec.pdf)

### 5.2 Voxel Dose Spectrum (剂量谱)
5.2 体素剂量谱

![Gamma Dose Spec](img/gamma_dose_spec.pdf) ![Proton Dose Spec](img/proton_dose_spec.pdf) ![BNCT Dose Spec](img/bnct_dose_spec.pdf)

### 5.3 2D Dose Maps
5.3 二维剂量分布图

![Gamma 2D XY](img/gamma_2d_xy.pdf) ![Gamma 2D XZ](img/gamma_2d_xz.pdf) ![Proton 2D XY](img/proton_2d_xy.pdf) ![Proton 2D XZ](img/proton_2d_xz.pdf) ![BNCT 2D XY](img/bnct_2d_xy.pdf) ![BNCT 2D XZ](img/bnct_2d_xz.pdf)

* * *

## 6\. Conclusions
6\. 结论

1.  **Proton 80 MeV T/N = 2.26** — Bragg peak on tumor, 2× improvement vs 150 MeV.
    质子 80 MeV，T/N = 2.26 — 布拉格峰位于肿瘤，相较于 150 MeV 有 2 倍提升。
2.  **BNCT 2000 ppm T/N = 67** — highest ratio. Neutron self-shielding limits returns above ~2000 ppm.
    BNCT 2000 ppm，T/N = 67 — 比值最高。中子自屏蔽效应限制了~2000 ppm 以上的回报。
3.  Gamma modalities give near-unity T/N (0.98–0.99).
    伽马模态的 T/N 值接近 1（0.98–0.99）。
4.  Depth-dose plots now show beam depth (0 = body surface), not world coordinates.
    深度剂量图现显示射束深度（0 = 体表），而非世界坐标。
5.  BNCT ppm comparison shows dose scales ~linearly from 50–2000 ppm, then saturates.
    BNCT ppm 对比显示，剂量标度~在 50–2000 ppm 范围内呈线性变化，随后趋于饱和。

* * *

*Geant4 11.4.1, G4NDL 4.7.1. G4ScoringBox mesh 0.5 mm voxels, 64k voxels. 100k events per modality, seed 42.
Geant4 11.4.1，G4NDL 4.7.1。G4ScoringBox 网格体素尺寸 0.5 mm，共 64k 体素。每种模态 10 万事件，随机种子 42。*