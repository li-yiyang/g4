# G4Plotter: Inline Histogram Plotting in Geant4 Visualization

G4Plotter allows rendering 1D/2D histograms from `G4AnalysisManager` directly inside a Geant4 visualization viewer. Currently supported by the ToolsSG driver.

Reference: `examples/basic/B5/plotter.mac`

## Setup

```bash
# Use ToolsSG driver for plotting support
/vis/sceneHandler/create TSG scene-handler-plotter
/vis/viewer/create scene-handler-plotter viewer-plotter 600x600-0+0
/vis/viewer/set/background 1 1 1

# Create plotter object and scene
/vis/plotter/create plotter-0
/vis/scene/create scene-plotter
/vis/scene/add/plotter plotter-0
/vis/sceneHandler/attach scene-plotter
```

## Layout

```bash
# Create a grid of plot regions (e.g. 2 columns x 2 rows)
/vis/plotter/setLayout plotter-0 2 2
```

## Attach Histograms to Regions

```bash
# Region index is 0-based, row-major
/vis/plotter/add/h1 <histo-id> plotter-0 0    # 1D histo in top-left
/vis/plotter/add/h1 <histo-id> plotter-0 1    # 1D histo in top-right
/vis/plotter/add/h2 <histo-id> plotter-0 2    # 2D histo in bottom-left
/vis/plotter/add/h2 <histo-id> plotter-0 3    # 2D histo in bottom-right
```

## Styling

### Named Styles

```bash
# Create and populate a style
/vis/plotting/style/select style-0
/vis/plotter/style/add bins_style.0.color blue
/vis/plotter/style/add bins_style.0.line_width 3
/vis/plotter/style/add infos_width 0.2
/vis/plotter/style/add infos_style.visible true

# Apply style to a specific region
/vis/plotter/addRegionStyle plotter-0 0 style-0

# Apply style to all regions
/vis/plotter/addStyle plotter-0 style-0
```

### Embedded Styles (ToolsSG)

| Style Name | Description |
|------------|-------------|
| `default` | Basic default style |
| `ROOT_default` | Mimics CERN/ROOT default plotting (needs freetype) |
| `hippodraw` | HippoDraw style |

```bash
/vis/plotter/addStyle plotter-0 ROOT_default
```

### Direct Region Parameters (without named styles)

```bash
/vis/plotter/addRegionParameter plotter-0 0 bins_style.0.color blue
/vis/plotter/addRegionParameter plotter-0 0 bins_style.0.line_width 3
```

## Style Key Reference (ToolsSG)

### Two-word keys (component.field)

| Key | Description |
|-----|-------------|
| `x_axis.modeling` | Axis modeling: `hplot`, `hippodraw` |
| `x_axis.divisions` | Tick division encoding (e.g. `510`) |
| `y_axis.title` | Y-axis title string |
| `z_axis.title` | Z-axis title string |

### Component style keys

```
background_style        infos_style         title_style
title_box_style         inner_frame_style   grid_style
wall_style
```

Component style fields:
```
infos_style.visible         (bool)
infos_style.font            (string, e.g. "roboto_bold.ttf")
infos_style.front_face      (cw/ccw)
```

### Axis sub-component style keys (three words)

```
x_axis.line_style          x_axis.ticks_style
x_axis.labels_style        x_axis.mag_style
x_axis.title_style
```

Axis style fields:
```
x_axis.labels_style.color       (color name or RGBA)
x_axis.labels_style.font        (font name)
x_axis.title_style.visible      (bool)
```

### Data representation keys (three words)

```
bins_style.<N>.color            (color of Nth histogram)
bins_style.<N>.line_width       (line width)
bins_style.<N>.visible          (bool)
errors_style.<N>.*              (error bar styling)
func_style.<N>.*                (function styling)
points_style.<N>.*              (point cloud styling)
legend_style.<N>.*              (legend styling)
```

N is 0-based histogram index.

### Fonts

Default: Hershey vector fonts (built-in, no dependencies).

With `-DGEANT4_USE_FREETYPE=ON`:
- `roboto_bold.ttf` — similar to Arial Bold
- `lato_regular.ttf` — similar to Helvetica
- Custom `.ttf` files via `TOOLS_FONT_PATH` environment variable

## Listing and Debugging

```bash
# List known named styles
/vis/plotter/style/list

# Print key/value pairs of a named style
/vis/plotter/style/print <style>

# Remove a named style
/vis/plotter/style/remove <style>

# Dump all available parameters for current plotter driver
/vis/tsg/plotter/printParameters
```

## Execution

```bash
# After setup, run beamOn to auto-update plots at end of run
/run/beamOn 100
```

## Usage with G4AnalysisManager

Create histograms in your application code first, then reference them by ID in plotting commands:

```cpp
#include <G4AnalysisManager.hh>
auto* am = G4AnalysisManager::Instance();
am->CreateH1("energy", "Energy Deposit", 100, 0, 10, "MeV"); // ID = 0
am->CreateH1("hits", "Hit Count", 50, 0, 50);                // ID = 1
```
