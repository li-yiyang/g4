---
name: geant4-visualization
description: >
  Use when the user wants to prettify Geant4 detector geometry, visualize
  simulation results with selected particle tracks, export visualization as a
  movie, create data analysis plots with G4Plotter, or build an end-user
  visualization application. Triggers on "prettify geometry", "visualize
  detector", "select tracks to draw", "make a movie", "vis movie", "plot
  histogram in vis", "G4Plotter", "trajectory color", "vis attributes",
  "end-user app", "save view to image", "export visualization", "trajectory
  filter", "time-slice visualization", "wireframe", "surface style".
metadata:
  pattern: pipeline
  steps: "5"
---

# Geant4 Visualization

Prettify detector geometry, visualize particle trajectories with selective
filtering, export images and movies, and plot analysis histograms inside the
Geant4 viewer.

**When loaded, ask the user questions to gather concrete preferences before
writing code or macros.** Never assume driver, colors, particle selection, or
output format.

---

## Style Guide

Generated code and macros follow project conventions:

- **Macro files:** `.mac` extension, use `/vis/` and `/control/` commands
- **C++ code:** Use `G4VisExecutive` for vis manager, `G4VisAttributes` for
  volume styling
- **Colors:** Use `G4Colour(r, g, b)` in C++ or named colors
  (`red`, `green`, `blue`, `cyan`, `magenta`, `yellow`, `white`, `black`,
  `gray`) in macros
- **Naming:** `snake_case` for variables, `vis_mana` for vis manager

---

## Interactive Workflow

Follow phases 1–5 in order. For each phase, ask questions, then produce output
(code, macros, or commands). Full command reference is in
`references/visualization-commands.md`.

### Phase 1 — Detector Geometry Prettification

Reference: `references/visualization-commands.md`

Ask:

1. **Which driver?** OpenGL (`OGL`, `OGLSQt`), Qt (`OGLIQt`), RayTracer
   (`RayTracer`), DAWNFILE (`DAWNFILE`) for publication-quality EPS, or
   TSG_OFFSCREEN for headless rendering. The Qt driver supports the most
   interactive features.
2. **Drawing style?** `wireframe` (transparent, edges only) or `surface`
   (opaque, shaded). Individual volumes can be forced to one style via
   `G4VisAttributes::SetForceWireframe()` or `SetForceSolid()`.
3. **Colors per volume?** Assign `G4VisAttributes` to logical volumes with
   custom colors, visibility toggles, and forced styles.
4. **Background color?** Default is black. Set with
   `/vis/viewer/set/background r g b` (0-1 range).
5. **Camera setup?** Perspective vs orthographic, viewpoint angles
   (theta/phi), target point, zoom level.
6. **Cut views?** Section plane (OpenGL) or cutaway planes to reveal
   internal structure.
7. **Coordinate axes?** Add with `/vis/scene/add/axes`.

C++ code pattern for assigning vis attributes:

```cpp
auto* vis_attr = new G4VisAttributes(G4Colour(0.0, 1.0, 1.0)); // cyan
vis_attr->SetForceWireframe(true);
logic_volume->SetVisAttributes(vis_attr);
```

Macro pattern for basic prettification:

```
/vis/open OGL
/vis/drawVolume
/vis/viewer/set/style surface
/vis/viewer/set/viewpointThetaPhi 70 20
/vis/scene/add/axes 0 0 0 500 mm
/vis/viewer/flush
```

To make outer walls transparent (wireframe) while keeping inner volumes
solid, force via `G4VisAttributes`:

```cpp
logic_outer->SetVisAttributes(
    new G4VisAttributes(G4Colour::White()));
logic_inner->SetVisAttributes(
    new G4VisAttributes(G4Colour::Cyan()));
// Use /vis/viewer/set/style surface for overall style;
// forced wireframe on outer will override
```

### Phase 2 — Trajectory Drawing & Filtering

Reference: `references/visualization-commands.md`

Ask:

1. **Which trajectories to show?** All, or a subset? If subset → use
   filters (Phase 2b).
2. **Trajectory drawing model?**
   - `drawByCharge` (default): blue=positive, red=negative, green=neutral
   - `drawByParticleID`: color by particle type (gamma=green, e-=red,
     e+=blue, proton=cyan, neutron=yellow by default)
   - `drawByOriginVolume`: color by where the track originated
   - `drawByEncounteredVolume`: color by volumes the track passed through
     (requires `rich` trajectories)
   - `drawByAttribute`: color by HepRep attribute (momentum, energy, etc.)
   - `generic`: all tracks same color
3. **Rich or smooth?** `rich` adds volume/energy/time info (needed for
   filtering by volume). `smooth` adds interpolated points on curved tracks.
4. **Time slicing?** Set `TimeSliceInterval` to animate particle
   propagation.
5. **Step points / auxiliary points?** Show discrete step markers or
   interpolated auxiliary points on trajectories.

Macro pattern for trajectory drawing:

```
/vis/scene/add/trajectories rich smooth
/vis/modeling/trajectories/create/drawByCharge
/vis/modeling/trajectories/drawByCharge-0/set 1 red
/vis/modeling/trajectories/drawByCharge-0/set -1 blue
/vis/modeling/trajectories/drawByCharge-0/set 0 green
/run/beamOn 10
```

#### Phase 2b — Trajectory Filtering

Ask:

1. **Filter by what?** Charge, particle type, originating volume, touched
   volume, or HepRep attribute.
2. **Mode?** `hard` (skip drawing, default) or `soft` (mark invisible,
   retrievable in HepRep browsers).
3. **Invert?** Pass everything *except* the selected items.

```
# Only show gamma tracks
/vis/filtering/trajectories/create/particleFilter
/vis/filtering/trajectories/particleFilter-0/add gamma

# Hide neutral particles
/vis/filtering/trajectories/create/chargeFilter
/vis/filtering/trajectories/chargeFilter-0/add 0
/vis/filtering/trajectories/chargeFilter-0/invert true
```

To accumulate multiple events in one view:

```
/vis/scene/endOfEventAction accumulate
```

### Phase 3 — Movie & Image Export

Reference: `references/movie-recipes.md`

Ask:

1. **Export type?** Static image or animated movie?
2. **For static images:** Which format? PDF, EPS, JPEG, PNG, PPM, SVG.
   OpenGL supports all; use `/vis/ogl/export`. Vector (`vectored`) or
   bitmap (`pixmap`)?
3. **For movies:** Which method?
   - **Qt built-in** (easiest): right-click → Movie Parameters → record
     while interacting
   - **View interpolation:** save key views, `/vis/viewer/interpolate`
     to fly through them with `export`
   - **Macro loop:** `control/loop` over camera angles, export per frame
   - **DAWNFILE:** EPS sequence → `convert` to PPM → `mpeg2encode`
   - **RayTracer:** JPEG sequence → convert → encode (slow, high quality)
4. **Framerate and resolution?** Resolution via
   `/vis/ogl/set/printSize W H`.

Quick static export:

```
/vis/ogl/set/printSize 2000 2000
/vis/ogl/export          # default PDF
```

Quick movie via interpolation:

```
# Set up scene with trajectories
/vis/scene/add/trajectories rich
/vis/modeling/trajectories/drawByCharge-0/default/setTimeSliceInterval 0.1 ns
/run/beamOn

# Save key views
/vis/viewer/set/viewpointThetaPhi 30 0
/vis/viewer/save
/vis/viewer/set/viewpointThetaPhi 30 90
/vis/viewer/save
# ... more saves ...

# Export all frames
/vis/viewer/interpolate ! ! ! ! export
```

For ffmpeg-based assembly after export:

```bash
ffmpeg -framerate 10 -pattern_type glob -i 'G4OpenGL*.pdf' -c:v libx264 -pix_fmt yuv420p output.mp4
```

### Phase 4 — Data Analysis Plots

Reference: `references/plotting-guide.md`

Ask:

1. **Do you need inline histogram plotting?** Uses G4Plotter with
   ToolsSG driver. Requires histograms created via `G4AnalysisManager`.
2. **How many histograms?** 1D, 2D, or mixed. What grid layout (1x1,
   2x2, 2x3)?
3. **Which histograms in which region?** Map histogram IDs to grid
   positions.
4. **Styling?** Use embedded styles (`ROOT_default`, `hippodraw`,
   `default`) or define custom styles with color, font, line width.
5. **Axes labels, title?** Set via axis style parameters.

Setup pattern:

```
/vis/sceneHandler/create TSG scene-handler-plotter
/vis/viewer/create scene-handler-plotter viewer-plotter 600x600-0+0
/vis/viewer/set/background 1 1 1
/vis/plotter/create plotter-0
/vis/scene/create scene-plotter
/vis/scene/add/plotter plotter-0
/vis/sceneHandler/attach scene-plotter
/vis/plotter/setLayout plotter-0 2 2
/vis/plotter/add/h1 0 plotter-0 0
/vis/plotter/add/h1 1 plotter-0 1
/vis/plotter/addStyle plotter-0 ROOT_default
/run/beamOn 1000
```

For simple analysis output *without* inline plotting, prefer
`G4AnalysisManager` with ROOT ntuple output — see the **geant4-planer**
skill Phase 4/5 for that workflow.

### Phase 5 — End-User Application Setup

Ask:

1. **Use mode?** Interactive GUI (`G4UIExecutive`) or batch (macro
   execution)?
2. **Which drivers should be available?** Compile with
   `GEANT4_USE_QT=ON`, `GEANT4_USE_OPENGL=ON` as needed. The
   `G4VisExecutive` auto- detects available drivers.
3. **Default driver?** Set via environment variable
   `G4VIS_DEFAULT_DRIVER` or `~/.g4session` configuration.
4. **Custom macro file?** Create a `vis.mac` that sets up the full
   visualization scene, ready for the end user to run with
   `/control/execute vis.mac`.

Minimal `main()` pattern:

```cpp
#include <G4VisExecutive.hh>
#include <G4UIExecutive.hh>

int main(int argc, char** argv) {
  // ... run manager, detector, physics, generator setup ...

  auto* vis_mana = new G4VisExecutive(argc, argv);
  vis_mana->Initialize();

  if (argc == 1) {
    // Interactive mode
    auto* ui = new G4UIExecutive(argc, argv);
    ui->SessionStart();
    delete ui;
  } else {
    // Batch mode: execute macro file
    G4UImanager* ui = G4UImanager::GetUIpointer();
    G4String cmd = "/control/execute " + G4String(argv[1]);
    ui->ApplyCommand(cmd);
  }

  delete vis_mana;
  return 0;
}
```

For production applications, also implement a `G4VTrajectory` subclass
for custom trajectory storage and a `DrawTrajectory` method for
driver-specific rendering.

---

## Code Generation Order

After gathering all answers, generate output in this order:

```
main() vis setup → vis.mac (scene + camera + style) →
  trajectory model/filter setup → movie/export setup →
  plotting setup (if needed)
```

- `.mac` files for command-line driven configuration (preferred).
- C++ code only when programmatic control is needed (custom trajectory
  drawing, attribute-based logic, or embedding `G4VisAttributes` in
  `DetectorConstruction`).

---

## Quick Reference

| Task | Key Command / API |
|------|------------------|
| Open viewer | `/vis/open OGL` |
| Draw world | `/vis/drawVolume` |
| Set wireframe/surface | `/vis/viewer/set/style surface` |
| Change color per volume | `logic->SetVisAttributes(new G4VisAttributes(G4Colour::Red()))` |
| Show trajectories | `/vis/scene/add/trajectories rich smooth` |
| Color by charge | `/vis/modeling/trajectories/create/drawByCharge` |
| Color by particle | `/vis/modeling/trajectories/create/drawByParticleID` |
| Filter tracks | `/vis/filtering/trajectories/create/particleFilter` |
| Export image | `/vis/ogl/export` |
| Make movie | `/vis/viewer/save` + `/vis/viewer/interpolate ... export` |
| Plot histogram | `/vis/plotter/create` + `/vis/plotter/add/h1` |
| Accumulate events | `/vis/scene/endOfEventAction accumulate` |
| Section view | `/vis/viewer/addCutawayPlane x y z m nx ny nz` |
| Invisible volume | `G4VisAttributes::GetInvisible()` |
| C++ vis manager | `new G4VisExecutive(argc, argv)` |
