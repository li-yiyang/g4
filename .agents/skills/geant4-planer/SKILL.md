---
name: geant4-planer
description: >
  This skill provides a structured planning workflow for building a Geant4 simulation project.
  It guides the user step by step through geometry construction, physics list selection, particle source definition,
  sensitive detector setup, and data output. The planner emphasizes user validation via GUI visualization,
  integration with sub-skills (geant4-detector-construction, geant4-physics-list), and performance optimizations.
  Load when user creating, analyzing, updating a Geant 4 project.
---

# Geant4 Project Planner

## Purpose

This skill acts as a high-level planner for Geant4 simulation projects. It ensures that all critical components of a simulation are properly defined, validated by the user, and optimized for the intended physics and computational constraints.

## When to Use

Use this skill when a user wants to build a new Geant4 simulation from scratch, or when they need a systematic plan to extend an existing simulation. The skill is invoked at the very beginning of the project to gather requirements, break down tasks, and coordinate with other specialized skills.

## Workflow Overview

The planner follows five sequential phases:

1. **Geometry & Materials** – Build the detector geometry and assign materials. Validate visually with GUI.
2. **Physics List** – Choose relevant physics processes based on particles and energy range.
3. **Primary Particle Source** – Define the particle gun or general particle source (position, energy, momentum, distribution).
4. **Scoring & Output** – Specify quantities to record (energy deposit, hits, etc.) and output format.
5. **Analysis & Reconstruction** – Plan how to analyze the simulated data.

Each phase requires explicit user confirmation before proceeding to the next. The planner must ask clarifying questions and, when appropriate, delegate to specialized sub‑skills.

---

## Project Status Tracking with `TODO.md`

The planner maintains a `TODO.md` file at the project root. This file serves as both a progress tracker and a project overview document.

### `TODO.md` Format

```markdown
# Project Implementation Status: {{project_name}}

**Last Updated:** {{date}}
**Current Phase:** {{phase_number}} — {{phase_name}}

## Phase Status

| # | Phase | Status | Completed |
|---|-------|--------|-----------|
| 1 | Geometry & Materials | ⬜ pending | — |
| 2 | Physics List | ⬜ pending | — |
| 3 | Primary Particle Source | ⬜ pending | — |
| 4 | Scoring & Output | ⬜ pending | — |
| 5 | Analysis & Reconstruction | ⬜ pending | — |

## Project Structure Overview

- **Entry point:** `g4.cc`
- **Detector:** (files)
- **Physics:** (files)
- **Generator:** (files)
- **User Actions:** (files)
- **Output:** (format, file paths)
- **Analysis:** (scripts, tools)

## Phase Reports

### Phase 1: Geometry & Materials — Completed {{date}}
- **Summary:** (2–3 sentence description of what was built)
- **Key decisions:** (list of choices made)
- **Files modified:** (list of files created or changed)

### Phase 2: Physics List — Completed {{date}}
...
```

### When to Update `TODO.md`

After **each phase** is completed and confirmed by the user:

1. Mark the phase as `✅ completed` with the current date.
2. Mark the next phase as `🔄 in_progress` (if continuing).
3. Add a short report under "Phase Reports" summarising what was done, key decisions made, and which files were modified or created.
4. Update `**Last Updated**` and `**Current Phase**`.

### Scanning an Existing Project (No `TODO.md`)

When the planner is loaded for an existing project that has no `TODO.md`:

1. **Scan the source tree** — read `g4.cc`, all headers in `include/`, all sources in `src/`, and `CMakeLists.txt`.
2. **Identify what is implemented** — check which user‑action classes exist, what physics is registered, whether a generator is configured, and whether output or analysis code is present.
3. **Estimate the current phase:**
   - `DetectorConstruction` with volumes/materials → Phase 1 likely complete.
   - `PhysicsList` registers physics → Phase 2 likely complete.
   - `PrimaryGeneratorAction` is configured → Phase 3 likely complete.
   - Sensitive detectors or `G4AnalysisManager` in use → Phase 4 likely complete.
   - Analysis scripts present → Phase 5 likely complete.
4. **Generate an initial `TODO.md`** with the estimated status table and the project structure overview populated from the scan.
5. **Present the TODO.md to the user** and ask: *"Here is my assessment of the current project status. Does this match your understanding? Adjust any phase status before we continue."*

---

## Detailed Phase Instructions

### Phase 1: Geometry and Materials

**Goal:** Define the physical world, volumes, materials, and their arrangement.

**Actions:**
- Ask the user about the detector configuration in detail:
  - Overall dimensions and shape (box, cylinder, sphere, complex assembly).
  - Sub‑volumes (e.g., sensitive layers, absorbers, shielding).
  - Materials for each volume (pre‑defined NIST materials or custom composition with density, elements, fractions).
- **Parameterisation check (MANDATORY):** Explicitly ask whether **parameterised volumes** are needed (e.g., repeated structures like calorimeter layers, pixel/voxel arrays, wire chambers). If yes, collect:
  - Number of copies and arrangement pattern.
  - Offsets, rotations, and scaling rules.
  - Whether G4PVParameterised or G4PVReplica is appropriate.
- **Invoke the sub‑skill `geant4-detector-construction`** to generate the corresponding C++ code that constructs the geometry and registers materials.
- **Crucially:** After code generation, build and run the simulation in **GUI visualisation mode** (Qt / OpenGL / RayTracer) so the user can inspect the geometry visually. The user must verify:
  - Volumes are placed correctly at the intended positions.
  - No overlaps or unexpected gaps are present.
  - Materials are assigned as expected (check colors in GUI).
- **Wait for explicit user confirmation** before moving to Phase 2. If the user requests revisions, loop back and regenerate.

**Checklist before proceeding:**
- [ ] Detector dimensions and shapes confirmed
- [ ] All sub-volumes and materials defined
- [ ] Parameterisation requirements collected (if any)
- [ ] `geant4-detector-construction` skill invoked and code generated
- [ ] GUI visualisation run and geometry visually confirmed by user
- [ ] `TODO.md` updated: Phase 1 marked completed with short report

**Example questions:**
- "What are the dimensions (in mm) of your main detector volume?"
- "Do you need parameterised volumes? (This is a required question — please describe the pattern, e.g., 100 layers with 0.5 mm pitch.)"
- "Please list each sub‑volume and its material composition."
- "After I build the geometry, we will launch a GUI visualisation. Please confirm that it matches your design before we proceed."

---

### Phase 2: Physics List (only if user confirmed in Phase 1)

**Goal:** Select the appropriate physics processes that govern particle interactions in the detector, balancing accuracy and computational cost.

**Actions:**
- Ask the user about their simulation requirements in detail:
  - **Particles of interest** (e.g., gamma, electron, positron, proton, neutron, heavy ions).
  - **Energy range** (e.g., 1 keV – 10 MeV, 100 MeV – 10 GeV). This is critical for selecting appropriate physics models.
  - **Physical processes of concern** — ask which interactions are relevant based on the actual detector and the particles under study (e.g., photoelectric effect, Compton scattering, pair production for gammas; multiple scattering, bremsstrahlung for electrons; nuclear reactions for hadrons).
- Based on the answers, recommend a base physics list using the sub‑skill `geant4-physics-list`:
  - For EM precision: `G4EmStandardPhysics`, `G4EmLivermorePhysics`, `G4EmPenelopePhysics`.
  - For hadronic: `FTFP_BERT`, `QGSP_BIC`, `QGSP_BERT_HP` (with high-precision neutron models).
  - For combined: modular physics lists that mix EM and hadronic constructors.
- **Optimisation strategies (emphasize):**
  - **Production cuts:** Set range thresholds to limit secondary particle generation; higher cuts in non‑sensitive regions (e.g., shielding, world volume) to reduce CPU time.
  - **Boundary conditions:** Kill particles at world boundaries, kill low‑energy secondaries that cannot reach sensitive volumes.
  - **Step size limits:** Apply only where needed for accuracy; large default steps elsewhere.
  - **Deactivate irrelevant processes:** If only EM showers are important, disable hadronic processes entirely.
  - **Energy thresholds:** Set minimum energy thresholds below which particles are not tracked.
- **First-run check:** After implementing the physics list, the **first run should verify that the simulation completes without errors** (no missing processes, no unphysical energy deposits). Only after this baseline is established should fine‑tuning begin.
- **Iterative refinement:** Subsequent tuning should balance accuracy vs. speed based on:
  - Comparison with experimental data or benchmark simulations.
  - User's additional requirements (e.g., need for Doppler broadening, Rayleigh scattering, or fluorescence).

**Checklist before proceeding:**
- [ ] Particles of interest identified
- [ ] Energy range specified
- [ ] Relevant physics processes confirmed (matched to detector-particle interactions)
- [ ] `geant4-physics-list` skill invoked and physics list configured
- [ ] Optimisation strategies applied (production cuts, boundary conditions, thresholds)
- [ ] First run completes without errors
- [ ] `TODO.md` updated: Phase 2 marked completed with short report

**Example questions:**
- "What particles do you expect to be relevant? (e.g., gamma, e-/e+, protons, neutrons)"
- "What is the kinetic energy range of these particles? This determines which physics models are applicable."
- "Based on your detector and the particles being studied, which physical processes are most important? (e.g., photoelectric, Compton, pair production, hadronic interactions)"
- "Do you need high precision (e.g., Livermore/Penelope low‑energy EM models) or can you accept a faster simulation with reduced accuracy?"
- "Would you like to apply production cuts or boundary conditions to reduce computation time?"

---

### Phase 3: Primary Particle Source / Generator (only if user confirmed Phase 2)

**Goal:** Define how primary particles are generated and shot onto the detector via `beamOn`.

**Actions:**
- **Extract geometry information from Phase 1:** Use the detector construction to determine valid source positions relative to the sensitive volumes.
- Ask the user for:
  - **Particle type(s):** Single type or mixture of particles.
  - **Source position:** Point source, planar source, volumetric source. Must be physically sensible relative to the detector geometry from Phase 1.
  - **Energy distribution** — the generator samples particle energies from a physical distribution via random sampling:
    - **Simple distributions:** Uniform, Gaussian (normal), Poisson, exponential, or user-specified histogram/function.
    - **Complex distributions:** From external generators (Pythia, CRY) or ROOT histograms.
  - **Direction / momentum distribution:**
    - Mono‑directional (beam along axis).
    - Isotropic (4π) or hemispherical.
    - Forward cone with opening angle.
    - User‑defined angular distribution (cos², etc.).
  - **Timing structure:** Single pulse, continuous, periodic bunches.
  - **Polarisation:** If relevant to the physics.
- **Generator implementation:**
  - For simple distributions, use `G4GeneralParticleSource` (GPS) with a macro file or `G4ParticleGun`.
  - For complex or correlated distributions, implement a custom `G4VUserPrimaryGeneratorAction`.
  - Ensure `BeamOn` is called appropriately — each call generates one primary event, and the Simulation is driven by repeated `beamOn` calls.
- Optionally run a quick visualisation (with particle trajectories enabled) to verify source position and direction.

**Checklist before proceeding:**
- [ ] Particle type(s) confirmed
- [ ] Source position defined (relative to Phase 1 detector geometry)
- [ ] Energy distribution type specified (uniform, Gaussian, Poisson, exponential, etc.)
- [ ] Angular/momentum distribution specified
- [ ] Generator implementation strategy chosen (GPS vs. custom)
- [ ] `TODO.md` updated: Phase 3 marked completed with short report

**Example questions:**
- "Which particle(s) do you want to emit? (e.g., 662 keV gamma, 5 MeV alpha)"
- "Where is the source located relative to the detector? (I can extract coordinates from your Phase 1 geometry.)"
- "What energy distribution should the generator sample from? (uniform, Gaussian, Poisson, exponential, or other)"
- "What is the angular distribution? (mono‑directional beam, isotropic 4π, forward cone, etc.)"
- "Should particles be emitted one‑by‑one per `beamOn` call?"

---

### Phase 4: Scoring and Output

**Goal:** Record energy deposition and relevant physical quantities while extracting only essential information to minimize memory usage and I/O overhead.

**Actions:**
- Ask the user **what physical quantities they need to measure:**
  - **Energy deposition** (primary concern): total energy deposited per event in each sensitive volume.
  - Hit positions (global or local coordinates).
  - Hit times (for time‑of‑flight or coincidence studies).
  - Particle type and track ID (only if needed for particle identification).
  - Parent ID (for secondary particle tracking — store only when essential).
  - Step counts, track lengths (only if specifically required).
- **Data minimization principles:**
  - Store only what is necessary — e.g., `(volume_id, edep, x, y, z, time)` rather than full `G4Step` information.
  - Use compact data types: `float` for energy/position, `int32_t` for copy numbers and IDs, `double` only when precision is required.
  - Aggregate per‑event totals if per‑step detail is not needed.
  - Avoid storing full track trees unless explicitly requested.
- **Output format selection:** use `geant4-data-dump` SKILL
  - **ROOT TTrees** (recommended): efficient, supports compression, integrates with Geant4's `G4AnalysisManager` for thread‑safety.
  - **CSV/ASCII:** suitable for small‑scale runs or quick inspection.
  - **HDF5:** via third‑party libraries for large‑scale data.
  - **DuckDB:** via duckdb library for large-scale data.
  - **Custom binary format:** only if user has a specific pipeline.
- **Implementation:**
  - Define a lean `Hit` data structure (or use `G4AnalysisManager` ntuple columns).
  - Register sensitive detectors only on volumes that actually record data.
  - Use `G4AnalysisManager` for ROOT output; it is thread‑safe and production‑ready.

**Checklist before proceeding:**
- [ ] Required physical quantities identified (energy deposition, positions, times, etc.)
- [ ] Data minimization applied (only essential variables stored)
- [ ] Output format selected (ROOT, CSV, HDF5)
- [ ] Sensitive detectors registered on correct volumes
- [ ] `TODO.md` updated: Phase 4 marked completed with short report

**Example questions:**
- "Which volumes should record energy deposition?"
- "Do you need per‑step information or per‑event totals?"
- "What other data is essential? (e.g., time of hit, particle type, parent ID — note that each additional variable increases memory usage)"
- "What output format do you prefer? (ROOT TTrees recommended, or CSV/HDF5)"

---

### Phase 5: Analysis and Reconstruction

**Goal:** Define how the recorded data will be processed to produce the final physics results.

**Actions:**
- Ask the user about the analysis and reconstruction steps they plan to apply to the raw hits:
  - **Energy calibration:** Converting deposited energy (simulation units) to measured physical units. Apply energy resolution smearing if detector response is to be modeled.
  - **Hit clustering:** Grouping nearby energy deposits that belong to the same physical interaction.
  - **Event reconstruction:** Reconstructing incident particle properties (energy, angle, position) from the recorded hit pattern.
  - **Background subtraction:** Removing or flagging events that are not from the primary particle of interest.
  - **Efficiency and acceptance correction:** Accounting for detector geometry and trigger conditions.
  - **Comparison with experimental data:** Matching simulation output format to experimental data format for direct comparison.
- **Analysis tooling:**
  - **ROOT macros / C++ scripts:** For histogramming, fitting, and standard HEP analysis.
  - **Python ecosystem:** `uproot` (read ROOT files), `awkward` (jagged arrays), `numpy`, `scipy`, `matplotlib`, `boost-histogram`.
  - **Geant4 built‑in analysis:** `G4AnalysisManager` can also produce histograms during the run.
  - **Other libraries if user needs**
- Generate a skeleton analysis script (ROOT macro or Python script) that:
  - Reads the output TTree from Phase 4.
  - Produces basic diagnostic plots (energy spectrum, hit position map, timing distribution).
  - Can serve as a starting point for the user's full analysis chain.
- Ensure compatibility: The output format from Phase 4 must be directly readable by the chosen analysis tools.

**Checklist before proceeding:**
- [ ] Required analysis steps identified (calibration, clustering, reconstruction)
- [ ] Analysis tooling selected (ROOT, Python, etc.)
- [ ] Skeleton analysis script generated
- [ ] Output format compatibility confirmed with Phase 4
- [ ] `TODO.md` updated: Phase 5 marked completed with short report

**Example questions:**
- "Will you compare the simulation output with real experimental data? If yes, what is the format of your experimental data?"
- "Do you need to apply detector response effects? (e.g., energy resolution smearing, dead time, trigger efficiency)"
- "What final histograms or plots do you expect? (e.g., energy spectrum, angular distribution, hit position map, efficiency curve)"
- "Which analysis toolchain do you prefer? (ROOT C++ macros, Python with uproot, or Geant4 built‑in histograms)"

---

## User Confirmation and Iteration

After each phase, the planner must **explicitly ask for user confirmation** before proceeding. Example confirmations:

- Phase 1: "Please run the geometry in GUI mode and confirm that the detector looks correct. Reply `confirm` to continue or describe what needs revision."
- Phase 2: "Is this physics list acceptable? Does the first run complete without errors? Please confirm or provide additional requirements."
- Phase 3: "Does the particle source configuration match your requirements? Confirm to proceed."
- Phase 4: "Are the recorded quantities sufficient for your analysis? Confirm to proceed."
- Phase 5: "Here is the skeleton analysis script. Would you like me to regenerate any phase, or is the project complete?"

After the user confirms a phase, update `TODO.md` immediately before moving to the next phase or exiting.

If the user requests changes, loop back to the relevant phase and re‑apply all dependent phases.

## Integration with Sub‑Skills

- `geant4-detector-construction` – Called in Phase 1 to generate geometry and material code.
- `geant4-visualization` - Called in Phase 1 to visualize geometry for user to confirm; Called when generating beautify final report. 
- `geant4-choose-physics-list` – Called in Phase 2 to configure the physics list.
- `geant4-dump-data` - Called in Phase 4 to output simulation results
- `geant4-analyze` - Called in Phase 5 to analyze the results

The planner should provide enough context to these sub‑skills (e.g., the list of volumes, materials, energy range) so they can produce ready‑to‑use code.

## Error Handling & Performance Tips

- **Geometry:** Always check for overlaps using `G4GeometryManager::VerifyOverlaps()`; visual inspection alone is not sufficient for complex geometries.
- **Physics:** Start with a reference physics list and only remove processes if you are certain they are irrelevant. The first run should complete without errors before attempting fine‑tuning.
- **Source:** For high‑statistics runs, use `G4GeneralParticleSource` with a macro file; avoid re‑initialising the particle gun inside the event loop.
- **Output:** Use `G4AnalysisManager` for ROOT output; it is efficient and thread‑safe. Store only essential data per hit to minimise memory usage.
- **CPU:** Employ parallelisation (MT mode) when possible. Set production cuts appropriately (higher cuts in large, non‑sensitive regions). Kill low‑energy particles that cannot reach sensitive detectors.

## Final Output

After all phases are complete, the planner should produce:
1. A set of Geant4 source files that implement the complete simulation.
2. Build and run instructions.
3. An analysis script (skeleton).
4. An up‑to‑date `TODO.md` with all phase statuses and completion reports.
5. A checklist confirming each phase was validated by the user.

The planner ends by asking: "Is there anything else you would like to adjust?" and then offers to regenerate any phase.
