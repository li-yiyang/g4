# Movie Making Recipes

Reference: Geant4 `examples/extended/visualization/movies`

## Method 1: View Interpolation (OpenGL / Qt)

Easiest approach. Save key views, then interpolate between them.

```bash
# 1. Set up scene
/vis/open OGL
/vis/drawVolume
/vis/viewer/set/style surface

# 2. Save a sequence of views (camera positions)
/vis/viewer/set/viewpointThetaPhi 30 0
/vis/viewer/save
/vis/viewer/set/viewpointThetaPhi 30 90
/vis/viewer/save
# ... repeat for desired views ...

# 3. Preview interpolation
/vis/viewer/interpolate

# 4. Export all frames as images
/vis/viewer/interpolate ! ! ! ! export
```

### Time-Based Interpolation (particles appear to move)

```bash
/vis/scene/add/trajectories rich
/vis/modeling/trajectories/drawByCharge-0/default/setTimeSliceInterval 0.01 ns
/run/beamOn

/vis/viewer/set/timeWindow/displayLightFront true 0 0 -50 cm -0.5 ns
/vis/viewer/set/timeWindow/displayHeadTime true
/vis/viewer/set/timeWindow/fadeFactor 1
/vis/viewer/set/timeWindow/startTime 0 ns 1 ns
/vis/viewer/save
/vis/viewer/set/timeWindow/startTime 1 ns 1 ns
/vis/viewer/save
# ... add more time steps + camera moves ...

/vis/viewer/interpolate
/vis/viewer/interpolate ! ! ! ! export
```

## Method 2: Macro Loop (any driver)

Create `movie.mac`:

```
/vis/open OGL 600x600-0+0
/vis/drawVolume
/vis/viewer/set/style surface
/vis/viewer/set/projection perspective 50 deg
/control/alias phi 30
/control/loop movie.loop theta 0 360 1
```

Create `movie.loop`:

```
/vis/viewer/set/viewpointThetaPhi {theta} {phi}
/vis/ogl/export
```

Run:

```bash
./your-app movie.mac
```

## Method 3: Qt Built-in Recording

Qt driver has built-in movie recording with no macro needed:

1. Run with Qt driver: `./your-app` (or `/vis/open OGLIQt`)
2. Right-click on viewer -> "Action" -> "Movie parameters"
3. Set MPEG encoder path if not auto-detected
4. Set output movie name
5. **SPACE** to start/pause recording, **RETURN** to stop
6. Manipulate the scene (rotate, zoom, run events) while recording

## Method 4: DAWNFILE -> EPS -> MPEG

```bash
# Set up DAWN batch mode
export DAWN_BATCH=1
alias dawn='dawn -d'

# Run simulation with DAWNFILE driver, changing camera each event
# Produces g4_00.eps, g4_01.eps, ...
```

Convert EPS to PPM:

```bash
for i in g4_*.eps; do
  j=$(basename $i .eps)
  convert $i $j.ppm
done
```

Encode to MPEG:

```bash
make_mpeg2encode_parfile.sh g4_*ppm
# Edit mpeg2encode.par: set format=2 (ppm), h_size, v_size
mpeg2encode mpeg2encode.par DAWN.mpg
open DAWN.mpg  # macOS
```

## Method 5: RayTracer -> JPEG -> MPEG

```bash
/vis/open RayTracerX 600x600-0+0
/vis/viewer/reset
/vis/viewer/set/style surface
/control/alias phi 30
/control/loop movie.loop theta 0 360 1
# Produces g4RayTracer*.jpeg (slow! ~3 days for 360 frames)
```

Convert and encode:

```bash
for i in g4RayTracer*jpeg; do
  j=$(basename $i .jpeg)
  convert $i $j.ppm
done
make_mpeg2encode_parfile.sh g4RayTracer*ppm
mpeg2encode mpeg2encode.par g4RayTracer.mpg
```

## Method 6: iMovie (macOS only)

1. Export frames as PDF via `/vis/ogl/export`
2. Import PDF files into iMovie
3. Reduce clip length to 0.1s (minimum)
4. Export to file, play at 2x

## Post-Processing Tools

| Tool | Purpose |
|------|---------|
| `convert` (ImageMagick) | Convert EPS/JPEG to PPM |
| `make_mpeg2encode_parfile.sh` | Generate mpeg2encode parameter file |
| `mpeg2encode` | Encode PPM sequence to MPEG |
| `ffmpeg` | Alternative: `ffmpeg -framerate 10 -i %04d.jpg output.mp4` |
| iMovie / QuickTime | macOS native movie assembly |
