# Geant4 Visualization Command Reference

## Driver Management

| Command | Description |
|---------|-------------|
| `/vis/open [driver]` | Create scene handler + viewer. Omit driver to select at runtime. |
| `/vis/list` | List registered graphic systems and available drivers |
| `/vis/verbose [N]` | Set visualization verbosity (0-3) |

Candidates: `OGL OGLI OGLIQt OGLS OGLSQt Qt RayTracer DAWNFILE HepRepFile HepRepXML VRML2FILE TSG_OFFSCREEN gMocrenFile ATree`

## Scene Management

| Command | Description |
|---------|-------------|
| `/vis/scene/create [name]` | Create an empty scene |
| `/vis/scene/add/volume` | Add a physical volume to the scene |
| `/vis/scene/add/logicalVolume <name>` | Add a logical volume to the scene |
| `/vis/scene/add/trajectories [smooth] [rich]` | Add trajectories. `smooth`: extra points on curves. `rich`: extra info (volume names, energy, time) |
| `/vis/scene/add/hits` | Add hits to the scene |
| `/vis/scene/add/magneticField` | Draw magnetic field arrows |
| `/vis/scene/add/electricField` | Draw electric field arrows |
| `/vis/scene/add/axes [x] [y] [z] [length] [unit]` | Draw coordinate axes |
| `/vis/scene/add/text [x] [y] [z] [unit] [size] [dx] [dy] [text]` | Draw text label |
| `/vis/sceneHandler/attach [scene]` | Attach scene to current scene handler |
| `/vis/scene/endOfEventAction [refresh/accumulate]` | Clear per event (`refresh`) or accumulate (`accumulate`) |
| `/vis/scene/endOfRunAction [refresh/accumulate]` | Clear per run or accumulate |

## View / Camera

| Command | Description |
|---------|-------------|
| `/vis/viewer/reset` | Reset camera to default |
| `/vis/viewer/set/viewpointThetaPhi [theta] [phi] [deg/rad]` | Set view direction |
| `/vis/viewer/set/viewpointVector [x] [y] [z]` | Set view direction by vector |
| `/vis/viewer/set/targetPoint [x] [y] [z] [unit]` | Set camera target |
| `/vis/viewer/zoom [factor]` | Zoom by factor |
| `/vis/viewer/zoomTo [factor]` | Set absolute zoom |
| `/vis/viewer/scaleTo [sx] [sy] [sz]` | Non-uniform scale |
| `/vis/viewer/pan [dx] [dy]` | Pan viewport |
| `/vis/viewer/set/style [wireframe/surface]` | Drawing style (w/s also work) |
| `/vis/viewer/set/projection [perspective/orthographic] [angle] [unit]` | Projection type |
| `/vis/viewer/set/background [r] [g] [b]` | Background color (0-1) |
| `/vis/viewer/centreOn <volume> [copyNo]` | Center camera on volume |
| `/vis/viewer/centreAndZoomInOn <volume> [copyNo]` | Center and zoom on volume |
| `/vis/viewer/refresh` | Redraw current scene |
| `/vis/viewer/update` | Update current scene |
| `/vis/viewer/flush` | Declare end of visualization |
| `/vis/viewer/save` | Save current view (for interpolation) |
| `/vis/viewer/interpolate [..!..export]` | Fly through saved views. Add `export` to write images. |
| `/vis/viewer/copyViewFrom <viewer-name>` | Copy camera from another viewer |

## Cut / Section Views

| Command | Description |
|---------|-------------|
| `/vis/viewer/set/sectionPlane on x y z unit nx ny nz` | Set section plane (OpenGL only) |
| `/vis/viewer/addCutawayPlane x y z unit nx ny nz` | Add cutaway plane |
| `/vis/viewer/set/cutawayMode [add/multiply]` | Union or intersection of cuts |
| `/vis/viewer/clearCutawayPlanes` | Remove all cut planes |

## Culling

| Command | Description |
|---------|-------------|
| `/vis/viewer/set/culling global [true/false]` | Master culling switch |
| `/vis/viewer/set/culling invisible [true/false]` | Cull invisible volumes |
| `/vis/viewer/set/culling density [true/false] [threshold] [unit]` | Cull low-density volumes (default 0.01 g/cm3) |
| `/vis/viewer/set/culling coveredDaughters [true/false]` | Cull occluded daughters |

## Trajectory Drawing Models

| Command | Description |
|---------|-------------|
| `/vis/modeling/trajectories/create/generic` | Create generic model (all same style) |
| `/vis/modeling/trajectories/create/drawByCharge` | Color by charge (+1=blue, -1=red, 0=green) |
| `/vis/modeling/trajectories/create/drawByParticleID` | Color by particle type |
| `/vis/modeling/trajectories/create/drawByOriginVolume` | Color by originating volume |
| `/vis/modeling/trajectories/create/drawByEncounteredVolume` | Color by touched volume (requires rich) |
| `/vis/modeling/trajectories/create/drawByAttribute` | Color by HepRep attribute |
| `/vis/modeling/trajectories/list` | List registered models |
| `/vis/modeling/trajectories/select <model>` | Select current model |

Model configuration (per-instance, e.g. `drawByCharge-0`):
```
/vis/modeling/trajectories/drawByCharge-0/set 1 red
/vis/modeling/trajectories/drawByCharge-0/setRGBA -1 0.5 0.5 0.5 1
/vis/modeling/trajectories/drawByCharge-0/default/setLineColour cyan
/vis/modeling/trajectories/drawByCharge-0/default/setDrawStepPts true
/vis/modeling/trajectories/drawByCharge-0/default/setTimeSliceInterval 0.1 ns
```

Context defaults for any model:
```
/vis/modeling/trajectories/<model>/default/setLineColour <color>
/vis/modeling/trajectories/<model>/default/setDrawAuxPts [true/false]
/vis/modeling/trajectories/<model>/default/setAuxPtsSize [n]
/vis/modeling/trajectories/<model>/default/setDrawStepPts [true/false]
/vis/modeling/trajectories/<model>/default/setStepPtsSize [n]
/vis/modeling/trajectories/<model>/default/setStepPtsColour <color>
/vis/modeling/trajectories/<model>/default/setTimeSliceInterval <value> <unit>
```

## Trajectory Filtering

| Command | Description |
|---------|-------------|
| `/vis/filtering/trajectories/mode [hard/soft]` | Hard = skip drawing. Soft = mark invisible. |
| `/vis/filtering/trajectories/create/chargeFilter` | Filter by charge |
| `/vis/filtering/trajectories/create/particleFilter` | Filter by particle type |
| `/vis/filtering/trajectories/create/originVolumeFilter` | Filter by origin volume |
| `/vis/filtering/trajectories/create/touchedVolumeFilter` | Filter by touched volume (requires rich) |
| `/vis/filtering/trajectories/create/attributeFilter` | Filter by attribute |
| `/vis/filtering/trajectories/list` | List active filters |

Per-filter configuration (e.g. `particleFilter-0`):
```
/vis/filtering/trajectories/particleFilter-0/add gamma
/vis/filtering/trajectories/particleFilter-0/add e-
/vis/filtering/trajectories/particleFilter-0/invert true
/vis/filtering/trajectories/particleFilter-0/verbose true
/vis/filtering/trajectories/particleFilter-0/active false
```

## Image Export (OpenGL)

| Command | Description |
|---------|-------------|
| `/vis/ogl/export` | Export current view (default PDF) |
| `/vis/ogl/set/printMode [vectored/pixmap]` | Vector or bitmap output |
| `/vis/ogl/set/printFilename <name>` | Set output filename |
| `/vis/ogl/set/printSize <w> <h>` | Set output resolution in pixels |

## Event Control

| Command | Description |
|---------|-------------|
| `/vis/disable` | Suspend visualization during run |
| `/vis/enable` | Resume visualization |
| `/vis/reviewKeptEvents` | Review events kept during run |
| `/vis/drawOnlyToBeKeptEvents` | Show only events explicitly kept |
| `/event/keepCurrentEvent` | Keep current event for later review |

## Volume-Specific Drawing

| Command | Description |
|---------|-------------|
| `/vis/drawVolume [world/worlds/<name>]` | Compound: create scene, add volume, attach, draw |
| `/vis/drawLogicalVolume <name> [depth] [booleans] [voxels] [readout] [axes] [overlap]` | Draw logical volume detail |
| `/vis/set/extentForField xmin xmax ymin ymax zmin zmax unit` | Limit field arrow extent |
| `/vis/set/volumeForField <volume> [copyNo]` | Limit field arrows to volume |
| `/vis/viewer/set/specialMeshRendering [on/off]` | Optimize for parameterized volumes |

## Time Window (for time-based visualization)

```
/vis/viewer/set/timeWindow/displayLightFront true 0 0 -50 cm -0.5 ns
/vis/viewer/set/timeWindow/displayHeadTime true
/vis/viewer/set/timeWindow/fadeFactor 1
/vis/viewer/set/timeWindow/startTime 0 ns 1 ns
```

## HepRep Attributes

| Command | Description |
|---------|-------------|
| `/vis/list` | List available HepRep attributes for filtering/drawing |
