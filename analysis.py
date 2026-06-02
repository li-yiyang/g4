#!/usr/bin/env python3
"""Radiotherapy comparison analysis — scoring mesh (ROOT H3) version.

Reads Geant4 ROOT output: H3 histograms from G4ScoringBox + G4AnalysisManager.
Produces: depth-dose, energy/dose spectra, 2D dose maps, multi-modality/B-ppm overlay.

Usage:
  python3 analysis.py <g4out.root> [--title label] [--multi prefix] [--bnct-compare prefix]
"""

import sys
import os
import ROOT

VOXEL_MM = 0.5
VOXEL_VOL_MM3 = VOXEL_MM ** 3
VOXEL_VOL_M3 = VOXEL_VOL_MM3 * 1e-9
DENSITY_KGM3 = 1000.0
VOXEL_MASS_KG = VOXEL_VOL_M3 * DENSITY_KGM3
J_PER_MEV = 1.602176634e-13

BODY_ENTRY_X = 130.  # mm — phantom body +x surface


def edep_to_dose_gy(edep_mev):
    return edep_mev * J_PER_MEV / VOXEL_MASS_KG


def h3_nonzero(h3):
    vals = []
    for ix in range(1, h3.GetNbinsX() + 1):
        for iy in range(1, h3.GetNbinsY() + 1):
            for iz in range(1, h3.GetNbinsZ() + 1):
                v = h3.GetBinContent(ix, iy, iz)
                if v > 0:
                    vals.append(v)
    return vals


def make_edep_spectrum(h3, outname):
    vals = h3_nonzero(h3)
    if not vals:
        return
    xmax = max(vals) * 1.05
    h = ROOT.TH1D("edep_spec", ";Edep (MeV);Voxels", 200, 0, xmax)
    for v in vals:
        h.Fill(v)

    c = ROOT.TCanvas("c_edep", "", 800, 500)
    h.SetLineColor(ROOT.kRed + 1)
    h.SetFillColorAlpha(ROOT.kRed + 1, 0.3)
    h.Draw("HIST")
    h.GetXaxis().SetNdivisions(505)
    h.GetYaxis().SetNdivisions(505)
    c.SetLogy(1)
    c.SaveAs(outname)
    print(f"  Saved: {outname}")


def make_dose_spectrum(h3, outname):
    vals = h3_nonzero(h3)
    if not vals:
        return
    doses = [edep_to_dose_gy(v) for v in vals]
    xmax = max(doses) * 1.05
    h = ROOT.TH1D("dose_spec", ";Dose (Gy);Voxels", 200, 0, xmax)
    for d in doses:
        h.Fill(d)

    c = ROOT.TCanvas("c_dose", "", 800, 500)
    h.SetLineColor(ROOT.kBlue + 1)
    h.SetFillColorAlpha(ROOT.kBlue + 1, 0.3)
    h.Draw("HIST")
    h.GetXaxis().SetNdivisions(505)
    h.GetYaxis().SetNdivisions(505)
    c.SetLogy(1)
    c.SaveAs(outname)
    print(f"  Saved: {outname}")


def make_2d_projection(h3, axis, outname):
    if axis == 0:
        proj = h3.Project3DProfile("yx")
    elif axis == 1:
        proj = h3.Project3DProfile("zx")
    else:
        proj = h3.Project3DProfile("zy")

    if not proj or proj.GetEntries() == 0:
        return

    c = ROOT.TCanvas("c_2d", "", 700, 600)
    proj.SetStats(0)
    proj.Draw("COLZ")
    proj.GetXaxis().SetNdivisions(505)
    proj.GetYaxis().SetNdivisions(505)
    c.SetRightMargin(0.15)
    c.SaveAs(outname)
    print(f"  Saved: {outname}")


def make_depth_dose(h3_tumor, h3_nf, h3_nb, outname):
    nx_t = h3_tumor.GetNbinsX()
    nx_n = h3_nf.GetNbinsX()
    depth_min = BODY_ENTRY_X - h3_nf.GetXaxis().GetXmax()
    depth_max = BODY_ENTRY_X - h3_nb.GetXaxis().GetXmin()
    n_bins = nx_t + 2 * nx_n

    h = ROOT.TH1D("mesh_depth", ";Beam depth in body (mm);Edep (MeV)",
                  n_bins, depth_min, depth_max)

    for h3 in [h3_nb, h3_tumor, h3_nf]:
        for b in range(1, h3.GetNbinsX() + 1):
            x_world = h3.GetXaxis().GetBinCenter(b)
            depth = BODY_ENTRY_X - x_world
            s = 0
            for iy in range(1, h3.GetNbinsY() + 1):
                for iz in range(1, h3.GetNbinsZ() + 1):
                    s += h3.GetBinContent(b, iy, iz)
            if s > 0:
                h.Fill(depth, s)

    ymax = h.GetMaximum() * 1.1 if h.GetMaximum() > 0 else 1

    c = ROOT.TCanvas("c_depth", "", 800, 500)
    h.SetLineColor(ROOT.kBlack)
    h.SetFillColorAlpha(ROOT.kBlue, 0.2)
    h.Draw("HIST")
    h.GetXaxis().SetNdivisions(505)
    h.GetYaxis().SetNdivisions(505)

    d_tumor_entry = BODY_ENTRY_X - 90.
    d_tumor_exit = BODY_ENTRY_X - 70.
    tum_l = ROOT.TLine(d_tumor_entry, 0., d_tumor_entry, ymax)
    tum_r = ROOT.TLine(d_tumor_exit, 0., d_tumor_exit, ymax)
    tum_l.SetLineColor(ROOT.kRed)
    tum_l.SetLineStyle(2)
    tum_l.SetLineWidth(2)
    tum_r.SetLineColor(ROOT.kRed)
    tum_r.SetLineStyle(2)
    tum_r.SetLineWidth(2)
    tum_l.Draw()
    tum_r.Draw()

    c.SaveAs(outname)
    print(f"  Saved: {outname}")


def make_multi_depth_overlay(files, outname):
    c = ROOT.TCanvas("c_overlay", "", 900, 550)
    colors = [ROOT.kRed + 1, ROOT.kBlue + 1, ROOT.kGreen + 3,
              ROOT.kMagenta + 1, ROOT.kOrange + 1]
    hists = []
    files_open = []
    leg = ROOT.TLegend(0.6, 0.6, 0.88, 0.88)

    for i, (fname, label) in enumerate(files):
        if not os.path.exists(fname):
            continue
        f = ROOT.TFile(fname, "READ")
        h3t = f.Get("tumor_edep3d")
        h3nf = f.Get("normalf_edep3d")
        h3nb = f.Get("normalb_edep3d")
        if not h3t or not h3nf or not h3nb:
            f.Close()
            continue
        files_open.append(f)

        nx_t = h3t.GetNbinsX()
        nx_n = h3nf.GetNbinsX()
        depth_min = BODY_ENTRY_X - h3nf.GetXaxis().GetXmax()
        depth_max = BODY_ENTRY_X - h3nb.GetXaxis().GetXmin()
        n_bins = nx_t + 2 * nx_n

        hname = f"depth_overlay_{i}"
        h = ROOT.TH1D(hname, ";Beam depth in body (mm);Edep (MeV)",
                      n_bins, depth_min, depth_max)

        for h3 in [h3nb, h3t, h3nf]:
            for b in range(1, h3.GetNbinsX() + 1):
                x_world = h3.GetXaxis().GetBinCenter(b)
                depth = BODY_ENTRY_X - x_world
                s = 0
                for iy in range(1, h3.GetNbinsY() + 1):
                    for iz in range(1, h3.GetNbinsZ() + 1):
                        s += h3.GetBinContent(b, iy, iz)
                if s > 0:
                    h.Fill(depth, s)

        h.SetDirectory(0)
        h.SetLineColor(colors[i % len(colors)])
        h.SetLineWidth(2)
        hists.append(h)
        leg.AddEntry(h, label, "l")

    for f in files_open:
        f.Close()

    if not hists:
        return

    y_max = max(h.GetMaximum() for h in hists)
    hists[0].GetYaxis().SetRangeUser(0, y_max * 1.2)
    hists[0].Draw("HIST")
    for h in hists[1:]:
        h.Draw("HIST SAME")
    leg.Draw()

    ymax = y_max * 1.2
    d_tumor_entry = BODY_ENTRY_X - 90.
    d_tumor_exit = BODY_ENTRY_X - 70.
    tum_l = ROOT.TLine(d_tumor_entry, 0., d_tumor_entry, ymax)
    tum_r = ROOT.TLine(d_tumor_exit, 0., d_tumor_exit, ymax)
    tum_l.SetLineColor(ROOT.kRed)
    tum_l.SetLineStyle(2)
    tum_l.SetLineWidth(2)
    tum_r.SetLineColor(ROOT.kRed)
    tum_r.SetLineStyle(2)
    tum_r.SetLineWidth(2)
    tum_l.Draw()
    tum_r.Draw()

    c.SaveAs(outname)
    print(f"  Saved: {outname}")


def make_bnct_ppm_overlay(ppm_files, outname):
    """Overlay BNCT depth-dose at different B-10 ppm concentrations."""
    c = ROOT.TCanvas("c_bnct_ppm", "", 900, 550)
    colors = [ROOT.kBlue + 1, ROOT.kGreen + 3, ROOT.kOrange + 1,
              ROOT.kRed + 1, ROOT.kMagenta + 1]
    hists = []
    files_open = []
    leg = ROOT.TLegend(0.6, 0.6, 0.88, 0.88)

    for i, (fname, label) in enumerate(ppm_files):
        if not os.path.exists(fname):
            continue
        f = ROOT.TFile(fname, "READ")
        h3t = f.Get("tumor_edep3d")
        h3nf = f.Get("normalf_edep3d")
        h3nb = f.Get("normalb_edep3d")
        if not h3t or not h3nf or not h3nb:
            f.Close()
            continue
        files_open.append(f)

        nx_t = h3t.GetNbinsX()
        nx_n = h3nf.GetNbinsX()
        depth_min = BODY_ENTRY_X - h3nf.GetXaxis().GetXmax()
        depth_max = BODY_ENTRY_X - h3nb.GetXaxis().GetXmin()
        n_bins = nx_t + 2 * nx_n

        hname = f"bnct_ppm_{i}"
        h = ROOT.TH1D(hname, ";Beam depth in body (mm);Edep (MeV)",
                      n_bins, depth_min, depth_max)

        for h3 in [h3nb, h3t, h3nf]:
            for b in range(1, h3.GetNbinsX() + 1):
                x_world = h3.GetXaxis().GetBinCenter(b)
                depth = BODY_ENTRY_X - x_world
                s = 0
                for iy in range(1, h3.GetNbinsY() + 1):
                    for iz in range(1, h3.GetNbinsZ() + 1):
                        s += h3.GetBinContent(b, iy, iz)
                if s > 0:
                    h.Fill(depth, s)

        h.SetDirectory(0)
        h.SetLineColor(colors[i % len(colors)])
        h.SetLineWidth(2)
        hists.append(h)
        leg.AddEntry(h, label, "l")

        # Print T/N for this ppm
        vals_t = h3_nonzero(h3t)
        td = sum(vals_t) / (h3t.GetNbinsX() * h3t.GetNbinsY() * h3t.GetNbinsZ()) if vals_t else 0
        vals_f = h3_nonzero(h3nf)
        ndf = sum(vals_f) / (h3nf.GetNbinsX() * h3nf.GetNbinsY() * h3nf.GetNbinsZ()) if vals_f else 0
        vals_b = h3_nonzero(h3nb)
        ndb = sum(vals_b) / (h3nb.GetNbinsX() * h3nb.GetNbinsY() * h3nb.GetNbinsZ()) if vals_b else 0
        nd = (ndf + ndb) / 2.0
        print(f"  {label}: Tumor={td:.4f} MeV/vox, NormalF={ndf:.4f}, T/N={td/nd:.2f}" if nd > 0 else
              f"  {label}: Tumor={td:.4f} MeV/vox, NormalF={ndf:.4f}")

    for f in files_open:
        f.Close()

    if not hists:
        return

    y_max = max(h.GetMaximum() for h in hists)
    hists[0].GetYaxis().SetRangeUser(0, y_max * 1.2)
    hists[0].Draw("HIST")
    for h in hists[1:]:
        h.Draw("HIST SAME")
    leg.Draw()

    ymax = y_max * 1.2
    d_tumor_entry = BODY_ENTRY_X - 90.
    d_tumor_exit = BODY_ENTRY_X - 70.
    tum_l = ROOT.TLine(d_tumor_entry, 0., d_tumor_entry, ymax)
    tum_r = ROOT.TLine(d_tumor_exit, 0., d_tumor_exit, ymax)
    tum_l.SetLineColor(ROOT.kRed)
    tum_l.SetLineStyle(2)
    tum_l.SetLineWidth(2)
    tum_r.SetLineColor(ROOT.kRed)
    tum_r.SetLineStyle(2)
    tum_r.SetLineWidth(2)
    tum_l.Draw()
    tum_r.Draw()

    c.SaveAs(outname)
    print(f"  Saved: {outname}")


def main():
    if len(sys.argv) < 2:
        print("Usage: python3 analysis.py <g4out.root> [--title label] [--multi prefix] [--bnct-compare prefix]")
        sys.exit(1)

    fname = sys.argv[1]
    title_extra = ""
    multi_prefix = None
    bnct_prefix = None
    i = 2
    while i < len(sys.argv):
        if sys.argv[i] == "--title" and i + 1 < len(sys.argv):
            title_extra = sys.argv[i + 1]; i += 2
        elif sys.argv[i] == "--multi" and i + 1 < len(sys.argv):
            multi_prefix = sys.argv[i + 1]; i += 2
        elif sys.argv[i] == "--bnct-compare" and i + 1 < len(sys.argv):
            bnct_prefix = sys.argv[i + 1]; i += 2
        else:
            i += 1

    prefix = fname.replace(".root", "") + ("_" + title_extra if title_extra else "")

    f = ROOT.TFile(fname, "READ")
    h3_t = f.Get("tumor_edep3d")
    h3_nf = f.Get("normalf_edep3d")
    h3_nb = f.Get("normalb_edep3d")
    h1_depth = f.Get("depth_dose")

    if not h3_t or not h3_nf or not h3_nb:
        print("Error: missing H3 histograms")
        f.Close()
        sys.exit(1)

    for h3, name in [(h3_t, "Tumor"), (h3_nf, "NormalF"), (h3_nb, "NormalB")]:
        vals = h3_nonzero(h3)
        total = sum(vals)
        n_voxels = h3.GetNbinsX() * h3.GetNbinsY() * h3.GetNbinsZ()
        nonzero = len(vals)
        avg = total / n_voxels if n_voxels else 0
        print(f"{name}: {n_voxels} voxels, {nonzero} nonzero, total={total:.2f} MeV, avg={avg:.4f} MeV/voxel")

    vals_t = h3_nonzero(h3_t)
    td = sum(vals_t) / (h3_t.GetNbinsX() * h3_t.GetNbinsY() * h3_t.GetNbinsZ()) if vals_t else 0
    vals_f = h3_nonzero(h3_nf)
    ndf = sum(vals_f) / (h3_nf.GetNbinsX() * h3_nf.GetNbinsY() * h3_nf.GetNbinsZ()) if vals_f else 0
    vals_b = h3_nonzero(h3_nb)
    ndb = sum(vals_b) / (h3_nb.GetNbinsX() * h3_nb.GetNbinsY() * h3_nb.GetNbinsZ()) if vals_b else 0
    nd = (ndf + ndb) / 2.0
    print(f"\nDose density (MeV/vox): Tumor={td:.4f}, NormalF={ndf:.4f}, NormalB={ndb:.4f}")
    if nd > 0:
        print(f"T/N dose ratio: {td/nd:.3f}")

    if h1_depth and h1_depth.GetEntries() > 0:
        total = h1_depth.Integral()
        tumor = h1_depth.Integral(h1_depth.FindBin(70.), h1_depth.FindBin(90.) - 1)
        nf_edep = h1_depth.Integral(h1_depth.FindBin(90.), h1_depth.FindBin(120.) - 1)
        nb_edep = h1_depth.Integral(h1_depth.FindBin(50.), h1_depth.FindBin(70.) - 1)
        print(f"\nStepping depth-dose: Total={total:.1f} MeV, Tumor={tumor:.1f}, NF={nf_edep:.1f}, NB={nb_edep:.1f}")

    make_edep_spectrum(h3_t, f"{prefix}_tumor_edep_spec.pdf")
    make_edep_spectrum(h3_nf, f"{prefix}_normalf_edep_spec.pdf")
    make_dose_spectrum(h3_t, f"{prefix}_tumor_dose_spec.pdf")
    make_dose_spectrum(h3_nf, f"{prefix}_normalf_dose_spec.pdf")
    make_2d_projection(h3_t, 0, f"{prefix}_tumor_2d_xy.pdf")
    make_2d_projection(h3_t, 1, f"{prefix}_tumor_2d_xz.pdf")
    make_depth_dose(h3_t, h3_nf, h3_nb, f"{prefix}_mesh_depth.pdf")

    if multi_prefix:
        all_files = [
            ("outputs/gamma_co60.root", "Co-60 #gamma (1.25 MeV)"),
            ("outputs/gamma_linac.root", "LINAC #gamma (6 MV)"),
            ("outputs/proton.root", "Proton 80 MeV"),
            ("outputs/bnct_uniform.root", "BNCT uniform 2000 ppm"),
            ("outputs/bnct_shell.root", "BNCT shell 2000 ppm"),
        ]
        make_multi_depth_overlay(all_files, f"{multi_prefix}_depth_overlay.pdf")

    if bnct_prefix:
        ppm_files = [
            ("outputs/bnct_50ppm.root", "50 ppm B-10"),
            ("outputs/bnct_500ppm.root", "500 ppm B-10"),
            ("outputs/bnct_2000ppm.root", "2000 ppm B-10"),
            ("outputs/bnct_5000ppm.root", "5000 ppm B-10"),
        ]
        # Use available files
        available = [(fn, lb) for fn, lb in ppm_files if os.path.exists(fn)]
        if available:
            make_bnct_ppm_overlay(available, f"{bnct_prefix}_bnct_ppm_overlay.pdf")
        else:
            print("No BNCT ppm files found. Run with --density <ppm> and copy to outputs/bnct_XXXppm.root")

    f.Close()


if __name__ == "__main__":
    main()
