---
name: plot-style
description: Use when the user or agents want to write code to plot data with ROOT or matplotlib. Triggers on "plot data", "plot histogram", "ROOT plot", "matplotlib plot", "mplhep", "plot style", "make a figure", "visualize results", "energy spectrum", "formatting plot".
metadata:
  pattern: tool-wrapper
  domain: plotting
---

# plot-style

Provides publication-quality plotting conventions for ROOT and matplotlib. All rules
apply uniformly regardless of the plotting backend. When writing plotting code,
always apply these conventions.

## When to Use

- Writing ROOT plotting code (macros, C++ or PyROOT)
- Writing matplotlib / mplhep plotting code (Python)
- Creating histograms, 1D/2D plots, data-vs-MC comparisons
- Formatting axis labels, legends, ticks for publication

## When NOT to Use

- Pure data analysis with no visualization
- Non-plotting visualization (3D geometry views, GUI rendering)
- Plotting libraries other than ROOT or matplotlib (gnuplot, plotly, etc.)

---

## Universal Rules (apply to both ROOT and matplotlib)

1. **Axis ticks**: Keep 4–6 major tick labels per axis. Use `SetNdivisions` (ROOT) or `set_xticks` / `MaxNLocator` (matplotlib) to control this.

2. **LaTeX notation**:
   - Speed of light: `$\mathit{c}$` (italic)
   - Exponential: `$\mathrm{e}^{...}$` (roman "e")

3. **Non‑histogram plots**: Ensure axis ticks are not obscured by curves. Adjust axis ranges or tick positions so curves do not overlap tick labels.

4. **Legends**: Place legends where they do not cover the data curves. Use `frameon=False` (matplotlib) or `SetBorderSize(0)` (ROOT).

---

## ROOT Plotting

Load `references/root.md` for the full conventions. Quick start:

```cpp
gROOT->ProcessLine(".L lhcbStyle.C");
lhcbStyle();
```

Key points:
- Use the LHCb style (assets/lhcbStyle.C) as the base style.
- Disable the fit parameter panel: `gStyle->SetOptFit(0);`
- Never let the legend overlap data curves.

## matplotlib / mplhep Plotting

Load `references/matplotlib.md` for the full conventions. Quick start:

```python
import mplhep as hep
hep.style.use(hep.style.LHCb1)  # or "ROOT", "CMS", "ATLAS", "LHCb1", "LHCb2"
```

Key points:
- matplotlib noninteractive
- Use `mplhep.histplot()` for histogram plotting.
- Use `frameon=False` on legends.
- Use LaTeX labels for units and mathematical notation.

---

## Common Mistakes

| Mistake | Fix |
|---|---|
| Too many tick labels (10+) | Limit to 4–6 via `MaxNLocator` or `SetNdivisions` |
| Exponents shown as `exp(...)` | Use `$\mathrm{e}^{x}$` (roman e) |
| Legend covering curves | Place legend outside the plot area or in an empty corner |
| Fit panel shown in ROOT | Set `gStyle->SetOptFit(0)` |
| Raw `plt.hist()` without mplhep | Use `hep.histplot()` for HEP-style histograms |
| c shown in normal font | Use `$\mathit{c}$` for italic speed of light |

## Quick Reference

| Rule | ROOT | matplotlib |
|---|---|---|
| Tick count | `gStyle->SetNdivisions(505, "x")` | `ax.xaxis.set_major_locator(MaxNLocator(nbins=5))` |
| c (speed of light) | `#it{c}` | `$\mathit{c}$` |
| exp | `#mathrm{e}^{...}` | `$\mathrm{e}^{...}$` |
| Legend border | `SetBorderSize(0)` | `frameon=False` |
| Fit panel off | `gStyle->SetOptFit(0)` | N/A |
| Histogram style | LHCb style macro | `mplhep.histplot()` |
