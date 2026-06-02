# matplotlib / mplhep Plotting Conventions

## Style Setup

```python
import mplhep as hep
import matplotlib.pyplot as plt
import numpy as np

hep.style.use(hep.style.ROOT)  # defaults to CMS-like
# Alternatives: hep.style.CMS, hep.style.ATLAS, hep.style.LHCb1, hep.style.LHCb2
```

To reset to default:
```python
import matplotlib
matplotlib.style.use('default')
```

## Histogram Plotting

**Always use `mplhep.histplot()`** (or `mplhep.plot.histplot()`) instead of `plt.hist()`:

```python
# From pre-binned data (np.histogram tuple)
hist, bins = np.histogram(data, bins=50, range=(0, 200))
hep.histplot(hist, bins=bins, histtype="step", label="Data", yerr=True)

# From raw data (convenience wrapper matching plt.hist API)
hep.hist(data, bins=50, range=(0, 200), histtype="step", label="Data")
```

Key `histplot` parameters:
| Parameter | Options | Notes |
|---|---|---|
| `histtype` | `"step"`, `"fill"`, `"errorbar"`, `"bar"`, `"barstep"`, `"band"` | Use `"step"` for outline, `"fill"` for stacked components |
| `stack` | `True` / `False` | Stack multiple histograms in a single call |
| `yerr` | `True`, array, or `None` | `True` for auto sqrt(N) errors |
| `label` | str or list of str | Label(s) for legend |
| `flow` | `"show"`, `"sum"`, `"hint"`, `"none"` | Under/overflow handling |
| `density` | bool | Normalize to probability density |

### Stacked Histograms

```python
hep.histplot(
    [bkg1_hist, bkg2_hist, sig_hist],
    bins=bins,
    stack=True,
    histtype="fill",
    color=["grey", "green", "red"],
    label=["ttbar", "Z+jets", "Signal"],
    edgecolor="black",
    alpha=0.7,
)
```

### Data vs MC Comparison

```python
fig, (ax_main, ax_ratio) = plt.subplots(2, 1, gridspec_kw={"height_ratios": [3, 1]}, sharex=True)

# Main panel
hep.histplot([bkg_hist], bins=bins, stack=True, histtype="fill", ax=ax_main)
ax_main.errorbar(bin_centers, data_hist, yerr=np.sqrt(data_hist),
                 fmt="ko", label="Data")
ax_main.legend(frameon=False)

# Ratio panel
# ...
```

Or use the high-level `mplhep.comp.data_model()` function for automatic ratio/pull panels.

## Axis Ticks

- Target **4–6 major tick labels** per axis.

```python
import matplotlib.ticker as ticker

ax.xaxis.set_major_locator(ticker.MaxNLocator(nbins=5))
ax.yaxis.set_major_locator(ticker.MaxNLocator(nbins=5))
```

- Tick marks inside: `ax.tick_params(which="both", direction="in", top=True, right=True)`

## LaTeX Labels

```python
ax.set_xlabel(r"$\mathit{c}$")              # italic c (speed of light)
ax.set_xlabel(r"$\mathrm{e}^{-x}$")          # roman e for exponential
ax.set_xlabel(r"$m_{4l}$ [GeV/$\mathit{c}^2$]")
ax.set_ylabel(r"Events / 3 GeV")
ax.set_title(r"$\sqrt{s} = 13$ TeV")
```

Common LaTeX patterns:
| Output | matplotlib |
|---|---|
| Italic c | `$\mathit{c}$` |
| Roman e^... | `$\mathrm{e}^{...}$` |
| GeV/c² | `$\mathrm{GeV}/\mathit{c}^2$` |
| sqrt(s) | `$\sqrt{s}$` |

## Legends

```python
ax.legend(frameon=False, fontsize=12, loc="upper right")
```

- `frameon=False` removes the border box.
- Place legend where it does **not** cover curves/data points.
- If no clear space, use `loc="upper left"`, `loc="lower left"`, or place outside the axes.

## Non‑Histogram Plots (line plots, scatter)

For line/scatter plots, ensure axis ticks are not covered by curves:

```python
# Extend y-axis slightly beyond data range
ax.set_ylim(data_min * 0.9, data_max * 1.1)

# Or add padding
ax.margins(y=0.1)
```

## Experiment Labels

```python
hep.cms.label(rlabel="", data=True, lumi=10, year=2016)
hep.atlas.label(rlabel="", data=True, lumi=10)
hep.lhcb.label(rlabel="", data=True, lumi=10)
```

## 2D Histograms

```python
hep.hist2dplot(H, xbins=xbins, ybins=ybins, cbar=True)
```

## Common Patterns

### Figure with good proportions

```python
fig, ax = plt.subplots(figsize=(8, 6), dpi=150)
```

### Labeling axes (HEP convention: right-aligned xlabel, top-aligned ylabel)

```python
ax.set_xlabel(r"$m_{4l}$ [GeV]", loc="right")
ax.set_ylabel("Events", loc="top")
```

### Adding text annotations

```python
hep.add_text("Preliminary", loc="upper right")
hep.append_text(" 13 TeV", ax.texts[-1])
```

## References

- mplhep API: https://scikit-hep.org/mplhep/dev/api/
- mplhep User Guide: https://scikit-hep.org/mplhep/dev/guide/
- mplhep Gallery: https://scikit-hep.org/mplhep/dev/gallery/
- HSF matplotlib training: https://hsf-training.github.io/hsf-training-matplotlib/aio/index.html
