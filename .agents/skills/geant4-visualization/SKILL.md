---
name: geant4-visualization
description: >
  Load when the user wants to visualize Geant4 detector geometry, draw particle
  trajectories, export images/movies, or create inline histogram plots.
metadata:
  pattern: pipeline
  steps: "5"
---

# Geant4 Visualization

Prettify geometry, visualize trajectories with filtering, export images/movies, and plot histograms in the viewer. **Ask questions before writing code or macros.** Full command reference in `references/visualization-commands.md`.

## Interactive Workflow

Follow phases 1–5 in order.

### Phase 1 — Detector Geometry Prettification

Ask: driver (OGL/Qt/RayTracer/DAWNFILE/TSG_OFFSCREEN), drawing style (wireframe/surface), colors per volume, background color, camera (perspective/orthographic, theta/phi, zoom), cut/section views, coordinate axes.

C++ pattern:
```cpp
auto* attr = new G4VisAttributes(G4Colour(0.0, 1.0, 1.0)); // cyan
attr->SetForceWireframe(true);
logic_volume->SetVisAttributes(attr);
```

Macro pattern:
```
/vis/open OGL
/vis/drawVolume
/vis/viewer/set/style surface
/vis/viewer/set/viewpointThetaPhi 70 20
/vis/scene/add/axes 0 0 0 500 mm
```

### Phase 2 — Trajectory Drawing & Filtering

Ask: show all or subset? Drawing model: `drawByCharge` (blue=+, red=-, green=0), `drawByParticleID`, `drawByOriginVolume`, `drawByEncounteredVolume` (needs `rich`), `generic`. Rich or smooth? Time slicing? Step/auxiliary points?

Macro pattern:
```
/vis/scene/add/trajectories rich smooth
/vis/modeling/trajectories/create/drawByCharge
/run/beamOn 10
```

**Filtering:** Filter by charge, particle type, origin volume, touched volume, or HepRep attribute. Mode: `hard` (skip) or `soft` (invisible). Can invert. Accumulate events: `/vis/scene/endOfEventAction accumulate`.

### Phase 3 — Movie & Image Export

Reference: `references/movie-recipes.md`

Ask: static image or movie? Format (PDF/EPS/JPEG/PNG/SVG)? For movies: Qt built-in, view interpolation, macro loop, DAWNFILE, or RayTracer. Framerate, resolution.

Static export:
```
/vis/ogl/set/printSize 2000 2000
/vis/ogl/export
```

Movie via interpolation: save key views with `/vis/viewer/save`, then `/vis/viewer/interpolate ! ! ! ! export`. Assemble with ffmpeg.

### Phase 4 — Data Analysis Plots

Reference: `references/plotting-guide.md`

Ask: inline histogram plotting? How many histograms (1D/2D)? Grid layout? Which histograms in which positions? Styling (ROOT_default/hippodraw/custom)?

```
/vis/sceneHandler/create TSG scene-handler-plotter
/vis/viewer/create scene-handler-plotter viewer-plotter 600x600-0+0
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

For analysis without inline plotting, use `G4AnalysisManager` with ROOT ntuple output — see `geant4-planer` Phase 4/5.

### Phase 5 — End-User Application

Ask: interactive GUI or batch? Which drivers to compile? Default driver? Custom `vis.mac`?

```cpp
auto* vis_mana = new G4VisExecutive(argc, argv);
vis_mana->Initialize();
if (argc == 1) {
    auto* ui = new G4UIExecutive(argc, argv);
    ui->SessionStart();
} else {
    G4UImanager::GetUIpointer()->ApplyCommand("/control/execute " + G4String(argv[1]));
}
```

## Code Generation Order

```
main() vis setup → vis.mac → trajectory model/filter → movie/export → plotting
```

Prefer `.mac` files; use C++ only when programmatic control is needed.

## Quick Reference

| Task | Command / API |
|------|--------------|
| Open viewer | `/vis/open OGL` |
| Draw world | `/vis/drawVolume` |
| Style | `/vis/viewer/set/style surface` |
| Volume color | `logic->SetVisAttributes(new G4VisAttributes(G4Colour::Red()))` |
| Trajectories | `/vis/scene/add/trajectories rich smooth` |
| Color by charge | `/vis/modeling/trajectories/create/drawByCharge` |
| Filter tracks | `/vis/filtering/trajectories/create/particleFilter` |
| Export image | `/vis/ogl/export` |
| Make movie | `/vis/viewer/save` + `/vis/viewer/interpolate ... export` |
| Plot histogram | `/vis/plotter/create` + `/vis/plotter/add/h1` |
| Accumulate events | `/vis/scene/endOfEventAction accumulate` |
| Invisible volume | `G4VisAttributes::GetInvisible()` |
| C++ vis manager | `new G4VisExecutive(argc, argv)` |
