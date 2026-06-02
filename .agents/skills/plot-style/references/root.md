# ROOT Plotting Conventions

## Base Style

Use the LHCb publication-quality style macro from `assets/lhcbStyle.C`:

```cpp
gROOT->ProcessLine(".L lhcbStyle.C");
lhcbStyle();
```

This sets:
- Times New Roman font (132)
- Plain white background, no borders on pads/canvas
- Medium-bold lines (width 2.0)
- Tick marks on top and RHS of plots
- 505 x-divisions, 510 y-divisions (limits label count to ~5–6)
- Stat box and title off by default
- Legend border off

## Axis Ticks

- Target **4–6 major tick labels** per axis.
- The LHCb style sets `SetNdivisions(505, "x")` and `SetNdivisions(510, "y")` which gives ~5 ticks.
- For non‑histogram plots (graphs, TGraph), ensure curves do **not** cover tick labels. Extend axis ranges if needed.

## LaTeX via TLatex

```cpp
TLatex latex;
latex.SetTextFont(132);
latex.DrawLatex(x, y, "#it{c}");           // italic c (speed of light)
latex.DrawLatex(x, y, "#mathrm{e}^{-x}");  // roman e
```

Common LaTeX patterns in ROOT:
| Output | ROOT TLatex |
|---|---|
| Italic c | `#it{c}` |
| Roman e^... | `#mathrm{e}^{...}` |
| Subscript | `_{text}` |
| Superscript | `^{text}` |
| GeV/c² | `GeV/#it{c}^{2}` |

## Fit Panel

**Always disable** the default fit parameter panel:

```cpp
gStyle->SetOptFit(0);
```

This prevents the automatic statistics box showing fit parameters.

## Legends

```cpp
TLegend* leg = new TLegend(x1, y1, x2, y2);
leg->SetBorderSize(0);
leg->SetFillStyle(0);
leg->SetTextFont(132);
```

- Place legends in an **empty area** of the plot (top-right corner if clear, otherwise top-left or outside).
- The legend must not overlap curves or data points.

## Histograms

```cpp
TH1F* h = new TH1F("h", "", nbins, xmin, xmax);
h->SetLineWidth(2);
h->GetXaxis()->SetTitle("X axis label");
h->GetYaxis()->SetTitle("Y axis label");
h->Draw("E");  // "E" for error bars
```

- TGraphErrors: use `Draw("AP")` (Axis + Points).
- Multiple histograms: draw first with `Draw()` or `Draw("E")`, subsequent with `Draw("SAME E")`.

## Color Palette for 2D

The LHCb style uses a gray-scale-compatible palette:

```cpp
int colors[8] = {0, 5, 7, 3, 6, 2, 4, 1};
lhcbStyle->SetPalette(8, colors);
```

## Canvas Margins

Adjust for colz plots (need more right margin for color bar):

```cpp
lhcbStyle->SetPadRightMargin(0.12);  // increase from default 0.05
```

## LHCb Label (optional)

The LHCb style macro creates a TPaveText with "LHCb" at the top-left. To suppress or customize, modify the macro or draw your own label.
