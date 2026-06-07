---
name: plot-style
description: >
  Load when the user wants to create publication-quality plots with ROOT or
  matplotlib.
metadata:
  pattern: tool-wrapper
  domain: plotting
---

# plot-style

Publication-quality plotting conventions for ROOT and matplotlib.

## Universal Rules

1. **Axis ticks**: 4–6 major tick labels per axis (`SetNdivisions` / `MaxNLocator`).
2. **LaTeX**: `$\mathit{c}$` (italic), `$\mathrm{e}^{...}$` (roman e).
3. **Non-histogram plots**: adjust axis ranges so curves don't overlap tick labels.
4. **Legends**: place outside data curves. `frameon=False` (matplotlib) or `SetBorderSize(0)` (ROOT).

## ROOT

Load `references/root.md` for full conventions. Quick start:

```cpp
gROOT->ProcessLine(".L lhcbStyle.C");
lhcbStyle();
```

- Use LHCb style (assets/lhcbStyle.C) as base.
- `gStyle->SetOptFit(0)` — disable fit parameter panel.
- `gStyle->SetNdivisions(505, "x")` — control tick count.

## matplotlib / mplhep

Load `references/matplotlib.md` for full conventions. Quick start:

```python
import mplhep as hep
hep.style.use(hep.style.LHCb1)
```

- Use `mplhep.histplot()` for histogram plotting.
- `ax.xaxis.set_major_locator(MaxNLocator(nbins=5))` — control ticks.
- Use LaTeX labels for units and mathematical notation.
