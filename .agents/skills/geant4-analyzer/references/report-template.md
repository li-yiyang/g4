# Analysis Report Template

Generate a **simple, clear, meaningful** report. Avoid boilerplate.
Focus on: simulation condition → theoretical model → results → conclusion.

Save as `reports/analysis_report.md`. Plots go under `reports/img/`,
data under `reports/dat/`, analysis code under `reports/src/`.

---

# {{project_name}} — Analysis Report

**Date:** {{date}}
**Geant4 Version:** {{geant4_version}}

---

## 1. Simulation Condition

What was simulated, and under what conditions.

| Parameter | Value |
|-----------|-------|
| **Particle / source** | {{primary_particle}} ({{source_type}}: gun / GPS / beam) |
| **Distribution** | {{source_distribution}} (mono-energetic / spectrum / angular) |
| **Energy** | {{primary_energy}} {{primary_energy_unit}} {{energy_distribution_detail}} |
| **Position** | {{source_position}} (point / surface / volume) |
| **Direction** | {{source_direction}} (isotropic / collimated / beam) |
| **Physics list** | {{physics_list}} |
| **EM constructor** | {{em_constructor}} |
| **Production cuts** | {{production_cuts}} |
| **Energy cut / threshold** | {{energy_cut_threshold}} |
| **Number of events** | {{n_events}} |
| **Random seed** | {{random_seed}} |

### Detector summary

{{detector_summary}} — key geometry details: materials, sensitive volumes, dimensions.

---

## 2. Theoretical Model

The simple theory used to interpret the results.

**Model:** {{theory_name}}
**Formula(s):** `{{theory_formula}}`

| Parameter | Expected value | Unit |
|-----------|---------------|------|
| {{param1_name}} | {{param1_value}} | {{param1_unit}} |
| {{param2_name}} | {{param2_value}} | {{param2_unit}} |

**Assumptions:** {{theory_assumptions}} (e.g., point-like detector, no self-absorption, mono-energetic beam, single interaction)

**Expected features in the data:**
- {{expected_feature_1}}
- {{expected_feature_2}}

---

## 3. Results

Comparison of simulation vs. theory.

### Key numbers

| Quantity | Simulation | Theory | Agreement |
|----------|-----------|--------|-----------|
| {{quantity1}} | {{sim1}} ± {{err1}} | {{theory1}} | {{agreement1}} |
| {{quantity2}} | {{sim2}} ± {{err2}} | {{theory2}} | {{agreement2}} |

### Key plot(s)

| Plot | Description |
|------|-------------|
| `reports/img/{{plot1_filename}}` | {{plot1_description}} |
| `reports/img/{{plot2_filename}}` | {{plot2_description}} |

### Notable features

- {{feature_1}} (e.g., photopeak at expected energy, Compton edge at predicted position)
- {{feature_2}} (e.g., resolution consistent with detector dimensions)

---

## 4. Conclusion

{{conclusion_summary}} — state clearly whether simulation agrees with theory.

**Agreement:** {{agreement_status}} (excellent / good / fair / poor)

{{#if_discrepancy}}
**Discrepancy analysis:** {{discrepancy_explanation}} — possible causes: detector effects not modeled in simple theory, statistical fluctuation, physics model approximations.
{{/if_discrepancy}}

---

## 5. Verification

Self-check results from Phase 8.

| Check | Status |
|-------|--------|
| Photopeak / key feature at correct energy | {{check_peak_position}} |
| Physical bounds satisfied (no negative energies, E > 0) | {{check_physical_bounds}} |
| Compton edge at correct position | {{check_compton}} |
| No spurious artifacts | {{check_artifacts}} |
| Axis ranges physically meaningful | {{check_axes}} |

{{#if_planer_review}}
**Geant4-planer review performed:** {{planer_review_summary}}
{{/if_planer_review}}

---

## Files

| Path | Type |
|------|------|
| `reports/analysis_report.md` | This report |
| `reports/src/{{script_filename}}` | Analysis code |
| `reports/dat/{{data_filename}}` | Output data |
| `reports/img/{{plot_filenames}}` | Plots |
