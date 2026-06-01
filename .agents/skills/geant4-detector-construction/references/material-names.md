# Geant4 NIST Material Names — Quick Reference

Source: <https://geant4-userdoc.web.cern.ch/UsersGuides/ForApplicationDeveloper/html/Appendix/materialNames.html>

All NIST materials accessed via `G4NistManager::Instance()->FindOrBuildMaterial("G4_XXX")`.

---

## Simple Materials (Elements)

Gaseous elements at STP unless noted.

| Z | Name | Density (g/cm³) | I (eV) |
|:-:|------|:--------:|:------:|
| 1 | `G4_H` | 8.37e-05 | 19.2 |
| 2 | `G4_He` | 1.66e-04 | 41.8 |
| 3 | `G4_Li` | 0.534 | 40 |
| 4 | `G4_Be` | 1.848 | 63.7 |
| 5 | `G4_B` | 2.37 | 76 |
| 6 | `G4_C` | 2 | 81 |
| 7 | `G4_N` | 1.17e-03 | 82 |
| 8 | `G4_O` | 1.33e-03 | 95 |
| 9 | `G4_F` | 1.58e-03 | 115 |
| 10 | `G4_Ne` | 8.39e-04 | 137 |
| 11 | `G4_Na` | 0.971 | 149 |
| 12 | `G4_Mg` | 1.74 | 156 |
| 13 | `G4_Al` | 2.699 | 166 |
| 14 | `G4_Si` | 2.33 | 173 |
| 15 | `G4_P` | 2.2 | 173 |
| 16 | `G4_S` | 2 | 180 |
| 17 | `G4_Cl` | 2.99e-03 | 174 |
| 18 | `G4_Ar` | 1.66e-03 | 188 |
| 19 | `G4_K` | 0.862 | 190 |
| 20 | `G4_Ca` | 1.55 | 191 |
| 21 | `G4_Sc` | 2.989 | 216 |
| 22 | `G4_Ti` | 4.54 | 233 |
| 23 | `G4_V` | 6.11 | 245 |
| 24 | `G4_Cr` | 7.18 | 257 |
| 25 | `G4_Mn` | 7.44 | 272 |
| 26 | `G4_Fe` | 7.874 | 286 |
| 27 | `G4_Co` | 8.9 | 297 |
| 28 | `G4_Ni` | 8.902 | 311 |
| 29 | `G4_Cu` | 8.96 | 322 |
| 30 | `G4_Zn` | 7.133 | 330 |
| 31 | `G4_Ga` | 5.904 | 334 |
| 32 | `G4_Ge` | 5.323 | 350 |
| 33 | `G4_As` | 5.73 | 347 |
| 34 | `G4_Se` | 4.5 | 348 |
| 35 | `G4_Br` | 7.07e-03 | 343 |
| 36 | `G4_Kr` | 3.48e-03 | 352 |
| 37 | `G4_Rb` | 1.532 | 363 |
| 38 | `G4_Sr` | 2.54 | 366 |
| 39 | `G4_Y` | 4.469 | 379 |
| 40 | `G4_Zr` | 6.506 | 393 |
| 41 | `G4_Nb` | 8.57 | 417 |
| 42 | `G4_Mo` | 10.22 | 424 |
| 43 | `G4_Tc` | 11.5 | 428 |
| 44 | `G4_Ru` | 12.41 | 441 |
| 45 | `G4_Rh` | 12.41 | 449 |
| 46 | `G4_Pd` | 12.02 | 470 |
| 47 | `G4_Ag` | 10.5 | 470 |
| 48 | `G4_Cd` | 8.65 | 469 |
| 49 | `G4_In` | 7.31 | 488 |
| 50 | `G4_Sn` | 7.31 | 488 |
| 51 | `G4_Sb` | 6.691 | 487 |
| 52 | `G4_Te` | 6.24 | 485 |
| 53 | `G4_I` | 4.93 | 491 |
| 54 | `G4_Xe` | 5.49e-03 | 482 |
| 55 | `G4_Cs` | 1.873 | 488 |
| 56 | `G4_Ba` | 3.5 | 491 |
| 57 | `G4_La` | 6.154 | 501 |
| 58 | `G4_Ce` | 6.657 | 523 |
| 59 | `G4_Pr` | 6.71 | 535 |
| 60 | `G4_Nd` | 6.9 | 546 |
| 61 | `G4_Pm` | 7.22 | 560 |
| 62 | `G4_Sm` | 7.46 | 574 |
| 63 | `G4_Eu` | 5.243 | 580 |
| 64 | `G4_Gd` | 7.9004 | 591 |
| 65 | `G4_Tb` | 8.229 | 614 |
| 66 | `G4_Dy` | 8.55 | 628 |
| 67 | `G4_Ho` | 8.795 | 650 |
| 68 | `G4_Er` | 9.066 | 658 |
| 69 | `G4_Tm` | 9.321 | 674 |
| 70 | `G4_Yb` | 6.73 | 684 |
| 71 | `G4_Lu` | 9.84 | 694 |
| 72 | `G4_Hf` | 13.31 | 705 |
| 73 | `G4_Ta` | 16.654 | 718 |
| 74 | `G4_W` | 19.3 | 727 |
| 75 | `G4_Re` | 21.02 | 736 |
| 76 | `G4_Os` | 22.57 | 746 |
| 77 | `G4_Ir` | 22.42 | 757 |
| 78 | `G4_Pt` | 21.45 | 790 |
| 79 | `G4_Au` | 19.32 | 790 |
| 80 | `G4_Hg` | 13.546 | 800 |
| 81 | `G4_Tl` | 11.72 | 810 |
| 82 | `G4_Pb` | 11.35 | 823 |
| 83 | `G4_Bi` | 9.747 | 823 |
| 84 | `G4_Po` | 9.32 | 830 |
| 85 | `G4_At` | 9.32 | 825 |
| 86 | `G4_Rn` | 9.01e-03 | 794 |
| 87 | `G4_Fr` | 1 | 827 |
| 88 | `G4_Ra` | 5 | 826 |
| 89 | `G4_Ac` | 10.07 | 841 |
| 90 | `G4_Th` | 11.72 | 847 |
| 91 | `G4_Pa` | 15.37 | 878 |
| 92 | `G4_U` | 18.95 | 890 |
| 93 | `G4_Np` | 20.25 | 902 |
| 94 | `G4_Pu` | 19.84 | 921 |
| 95 | `G4_Am` | 13.67 | 934 |
| 96 | `G4_Cm` | 13.51 | 939 |
| 97 | `G4_Bk` | 14 | 952 |
| 98 | `G4_Cf` | 10 | 966 |

---

## NIST Compounds

### Common Detector & Structural Materials

| Name | Density | I (eV) | Notes |
|------|:-------:|:------:|-------|
| `G4_WATER` | 1.0 | 78 | H₂O, liquid |
| `G4_WATER_VAPOR` | 7.56e-04 | 71.6 | H₂O, gas |
| `G4_AIR` | 1.20e-03 | 85.7 | Dry air STP |
| `G4_Galactic` | 1e-25 | 21.8 | Vacuum (HEP) |
| `G4_CONCRETE` | 2.3 | 135.2 | Standard concrete |
| `G4_ALUMINUM_OXIDE` | 3.97 | 145.2 | Al₂O₃ |
| `G4_BGO` | 7.13 | 534.1 | Bismuth germanate scintillator |
| `G4_PbWO4` | 8.28 | — | Lead tungstate (HEP) |
| `G4_CADMIUM_TUNGSTATE` | 7.9 | 468.3 | CdWO₄ |
| `G4_CALCIUM_TUNGSTATE` | 6.062 | 395 | CaWO₄ |
| `G4_CESIUM_IODIDE` | 4.51 | 553.1 | CsI scintillator |
| `G4_SODIUM_IODIDE` | 3.667 | 452 | NaI scintillator |
| `G4_SILICON_DIOXIDE` | 2.32 | 139.2 | SiO₂ (quartz) |
| `G4_LEAD_OXIDE` | 9.53 | 766.7 | PbO |
| `G4_TITANIUM_DIOXIDE` | 4.26 | 179.5 | TiO₂ |
| `G4_GALLIUM_ARSENIDE` | 5.31 | 384.9 | GaAs, semiconductor |
| `G4_CADMIUM_TELLURIDE` | 6.2 | 539.3 | CdTe, semiconductor |
| `G4_BENZENE` | 0.879 | 63.4 | C₆H₆ |
| `G4_TOLUENE` | 0.867 | 62.5 | C₇H₈ |
| `G4_XYLENE` | 0.87 | 61.8 | C₈H₁₀ |

### Scintillators & Opticals

| Name | Density | I (eV) | Notes |
|------|:-------:|:------:|-------|
| `G4_PLASTIC_SC_VINYLTOLUENE` | 1.032 | 64.7 | Plastic scintillator (PVT) |
| `G4_STILBENE` | 0.971 | 67.7 | Organic scintillator |
| `G4_ANTHRACENE` | 1.283 | 69.5 | Organic scintillator |
| `G4_TERPHENYL` | 1.24 | 71.7 | Organic scintillator |
| `G4_NAPHTHALENE` | 1.145 | 68.4 | Organic scintillator |
| `G4_LANTHANUM_OXYBROMIDE` | 6.28 | 439.7 | LaOBr |
| `G4_LANTHANUM_OXYSULFIDE` | 5.86 | 421.2 | La₂O₂S |
| `G4_GADOLINIUM_OXYSULFIDE` | 7.44 | 493.3 | Gd₂O₂S |

### Plastics & Polymers

| Name | Density | I (eV) | Notes |
|------|:-------:|:------:|-------|
| `G4_POLYETHYLENE` | 0.94 | 57.4 | (C₂H₄)ₙ |
| `G4_POLYPROPYLENE` | 0.9 | 56.5 | (C₂H₄)ₙ |
| `G4_POLYSTYRENE` | 1.06 | 68.7 | (C₈H₈)ₙ |
| `G4_PLEXIGLASS` | 1.19 | 74 | PMMA / acrylic |
| `G4_LUCITE` | 1.19 | 74 | PMMA variant (HEP) |
| `G4_POLYCARBONATE` | 1.2 | 73.1 | Lexan |
| `G4_MYLAR` | 1.4 | 78.7 | Polyester film |
| `G4_TEFLON` | 2.2 | 99.1 | PTFE, (C₂F₄)ₙ |
| `G4_KAPTON` | 1.42 | 79.6 | Polyimide film |
| `G4_BAKELITE` | 1.25 | 72.4 | Phenolic resin |
| `G4_RUBBER_BUTYL` | 0.92 | 56.5 | Butyl rubber |
| `G4_RUBBER_NATURAL` | 0.92 | 59.8 | Natural rubber |
| `G4_RUBBER_NEOPRENE` | 1.23 | 93 | Neoprene |
| `G4_POLYVINYL_CHLORIDE` | 1.3 | 108.2 | PVC |
| `G4_POLYVINYLIDENE_CHLORIDE` | 1.7 | 134.3 | PVDC |
| `G4_POLYVINYLIDENE_FLUORIDE` | 1.76 | 88.8 | PVDF |
| `G4_NYLON-6-6` | 1.14 | 63.9 | Nylon 6/6 |
| `G4_NYLON-6-10` | 1.14 | 63.2 | Nylon 6/10 |
| `G4_NYLON-8062` | 1.08 | 64.3 | Nylon 8062 |
| `G4_NYLON-11_RILSAN` | 1.425 | 61.6 | Nylon 11 |

### Glasses

| Name | Density | I (eV) | Notes |
|------|:-------:|:------:|-------|
| `G4_Pyrex_Glass` | 2.23 | 134 | Borosilicate |
| `G4_GLASS_PLATE` | 2.4 | 145.4 | Soda-lime plate glass |
| `G4_GLASS_LEAD` | 6.22 | 526.4 | Lead glass |

### Biological & Tissue-Equivalent

| Name | Density | I (eV) | Notes |
|------|:-------:|:------:|-------|
| `G4_A-150_TISSUE` | 1.127 | 65.1 | A-150 tissue-equivalent plastic |
| `G4_MS20_TISSUE` | 1.0 | 75.1 | MS20 tissue substitute |
| `G4_TISSUE_SOFT_ICRP` | 1.03 | 72.3 | Soft tissue (ICRP) |
| `G4_TISSUE_SOFT_ICRU-4` | 1.0 | 74.9 | Soft tissue (ICRU-4) |
| `G4_TISSUE-METHANE` | 1.06e-03 | 61.2 | Tissue-equivalent gas |
| `G4_TISSUE-PROPANE` | 1.83e-03 | 59.5 | Tissue-equivalent gas |
| `G4_BONE_COMPACT_ICRU` | 1.85 | 91.9 | Compact bone (ICRU) |
| `G4_BONE_CORTICAL_ICRP` | 1.92 | 110 | Cortical bone (ICRP) |
| `G4_B-100_BONE` | 1.45 | 85.9 | B-100 bone equivalent |
| `G4_BLOOD_ICRP` | 1.06 | 75.2 | Blood |
| `G4_BRAIN_ICRP` | 1.04 | 73.3 | Brain tissue |
| `G4_LUNG_ICRP` | 1.04 | 75.3 | Lung tissue |
| `G4_SKIN_ICRP` | 1.09 | 72.7 | Skin |
| `G4_TESTIS_ICRP` | 1.04 | 75 | Testis |
| `G4_ADIPOSE_TISSUE_ICRP` | 0.95 | 63.2 | Adipose tissue |
| `G4_MUSCLE_SKELETAL_ICRP` | 1.05 | 75.3 | Skeletal muscle |
| `G4_MUSCLE_STRIATED_ICRU` | 1.04 | 74.7 | Striated muscle |
| `G4_EYE_LENS_ICRP` | 1.07 | 73.3 | Eye lens |

### Gases & Liquids

| Name | Density | I (eV) | Notes |
|------|:-------:|:------:|-------|
| `G4_METHANE` | 6.67e-04 | 41.7 | CH₄, gas |
| `G4_ETHANE` | 1.25e-03 | 45.4 | C₂H₆, gas |
| `G4_PROPANE` | 1.88e-03 | 47.1 | C₃H₈, gas |
| `G4_BUTANE` | 2.49e-03 | 48.3 | C₄H₁₀, gas |
| `G4_N-PENTANE` | 0.6262 | 53.6 | C₅H₁₂, liquid |
| `G4_N-HEXANE` | 0.6603 | 54 | C₆H₁₄, liquid |
| `G4_N-HEPTANE` | 0.6838 | 54.4 | C₇H₁₆, liquid |
| `G4_OCTANE` | 0.7026 | 54.7 | C₈H₁₈, liquid |
| `G4_AMMONIA` | 8.26e-04 | 53.7 | NH₃, gas |
| `G4_CARBON_DIOXIDE` | 1.84e-03 | 85 | CO₂, gas |
| `G4_NITROUS_OXIDE` | 1.83e-03 | 84.9 | N₂O, gas |
| `G4_ACETONE` | 0.7899 | 64.2 | C₃H₆O |
| `G4_ETHYL_ALCOHOL` | 0.7893 | 62.9 | C₂H₅OH |
| `G4_METHANOL` | 0.7914 | 67.6 | CH₃OH |
| `G4_GLYCEROL` | 1.2613 | 72.6 | C₃H₈O₃ |
| `G4_FREON-12` | 1.12 | 143 | CCl₂F₂ |
| `G4_FREON-13` | 0.95 | 126.6 | CClF₃ |

### Special & Other Compounds

| Name | Density | I (eV) | Notes |
|------|:-------:|:------:|-------|
| `G4_LITHIUM_FLUORIDE` | 2.635 | 94 | LiF |
| `G4_CALCIUM_FLUORIDE` | 3.18 | 166 | CaF₂ |
| `G4_BARIUM_FLUORIDE` | 4.89 | 375.9 | BaF₂ |
| `G4_CESIUM_FLUORIDE` | 4.115 | 440.7 | CsF |
| `G4_SILVER_BROMIDE` | 6.473 | 486.6 | AgBr |
| `G4_SILVER_CHLORIDE` | 5.56 | 398.4 | AgCl |
| `G4_SILVER_IODIDE` | 6.01 | 543.5 | AgI |
| `G4_MERCURIC_IODIDE` | 6.36 | 684.5 | HgI₂ |
| `G4_THALLIUM_CHLORIDE` | 7.004 | 690.3 | TlCl |
| `G4_PLUTONIUM_DIOXIDE` | 11.46 | 746.5 | PuO₂ |
| `G4_URANIUM_DICARBIDE` | 11.28 | 752 | UC₂ |
| `G4_URANIUM_MONOCARBIDE` | 13.63 | 862 | UC |
| `G4_URANIUM_OXIDE` | 10.96 | 720.6 | UO₂ |
| `G4_TUNGSTEN_HEXAFLUORIDE` | 2.4 | 354.4 | WF₆ |
| `G4_SODIUM_MONOXIDE` | 2.27 | 148.8 | Na₂O |
| `G4_POTASSIUM_OXIDE` | 2.32 | 189.9 | K₂O |
| `G4_FERROUS_OXIDE` | 5.7 | 248.6 | FeO |
| `G4_FERRIC_OXIDE` | 5.2 | 227.3 | Fe₂O₃ |
| `G4_LITHIUM_HYDRIDE` | 0.82 | 36.5 | LiH |
| `G4_MAGNESIUM_FLUORIDE` | 3.0 | 134.3 | MgF₂ |
| `G4_CALCIUM_OXIDE` | 3.3 | 176.1 | CaO |
| `G4_BORON_CARBIDE` | 2.52 | 84.7 | B₄C |
| `G4_BORON_OXIDE` | 1.812 | 99.6 | B₂O₃ |
| `G4_PHOTO_EMULSION` | 3.815 | 331 | Photographic emulsion |
| `G4_GEL_PHOTO_EMULSION` | 1.2914 | 74.8 | Gel in phot. emulsion |
| `G4_CELLULOSE_CELLOPHANE` | 1.42 | 77.6 | Cellophane |
| `G4_CELLULOSE_BUTYRATE` | 1.2 | 74.6 | Cellulose butyrate |
| `G4_CELLULOSE_NITRATE` | 1.49 | 87 | Cellulose nitrate |
| `G4_PARAFFIN` | 0.93 | 55.9 | C₂₅H₅₂ |
| `G4_SUCROSE` | 1.5805 | 77.5 | C₁₂H₂₂O₁₁ |

---

## HEP & Nuclear Materials

| Name | Density | I (eV) | Notes |
|------|:-------:|:------:|-------|
| `G4_lH2` | 0.0708 | 21.8 | Liquid hydrogen |
| `G4_lN2` | 0.807 | 82 | Liquid nitrogen |
| `G4_lO2` | 1.141 | 95 | Liquid oxygen |
| `G4_lAr` | 1.396 | 188 | Liquid argon |
| `G4_lBr` | 3.1028 | 343 | Liquid bromine |
| `G4_lKr` | 2.418 | 352 | Liquid krypton |
| `G4_lXe` | 2.953 | 482 | Liquid xenon |
| `G4_GRAPHITE` | 2.21 | 78 | Graphite |
| `G4_GRAPHITE_POROUS` | 1.7 | 78 | Porous graphite |
| `G4_BRASS` | 8.52 | — | Cu(62%)Zn(35%)Pb(3%) |
| `G4_BRONZE` | 8.82 | — | Cu(89%)Zn(9%)Pb(2%) |
| `G4_STAINLESS-STEEL` | 8.0 | — | Fe(74%)Cr(18%)Ni(8%) |
| `G4_CR39` | 1.32 | — | CR-39 plastic |
| `G4_OCTADECANOL` | 0.812 | — | C₁₈H₃₈O |

---

## Space (ISS) Materials

| Name | Density | I (eV) | Notes |
|------|:-------:|:------:|-------|
| `G4_KEVLAR` | 1.44 | — | C₁₄H₁₀O₂N₂ |
| `G4_DACRON` | 1.4 | — | C₁₀H₈O₄ |
| `G4_NEOPRENE` | 1.23 | — | C₄H₅Cl |

---

## Bio-Chemical Materials (DNA)

| Name | Density | I (eV) | Notes |
|------|:-------:|:------:|-------|
| `G4_DNA_ADENINE` | 1.0 | 72 | DNA adenine base |
| `G4_DNA_GUANINE` | 1.0 | 72 | DNA guanine base |
| `G4_DNA_CYTOSINE` | 1.0 | 72 | DNA cytosine base |
| `G4_DNA_THYMINE` | 1.0 | 72 | DNA thymine base |
| `G4_DNA_URACIL` | 1.0 | 72 | DNA uracil base |
| `G4_DNA_ADENOSINE` | 1.0 | 72 | DNA adenosine |
| `G4_DNA_GUANOSINE` | 1.0 | 72 | DNA guanosine |
| `G4_DNA_CYTIDINE` | 1.0 | 72 | DNA cytidine |
| `G4_DNA_URIDINE` | 1.0 | 72 | DNA uridine |
| `G4_DNA_A` | 1.0 | 72 | DNA A nucleotide |
| `G4_DNA_G` | 1.0 | 72 | DNA G nucleotide |
| `G4_DNA_C` | 1.0 | 72 | DNA C nucleotide |
| `G4_DNA_U` | 1.0 | 72 | DNA U nucleotide |
| `G4_DNA_MU` | 1.0 | 72 | DNA methyluridine |
| `G4_CYTOSINE` | 1.55 | 72 | Cytosine |
| `G4_THYMINE` | 1.23 | 72 | Thymine |
| `G4_URACIL` | 1.32 | 72 | Uracil |
| `G4_ADENINE` | 1.6 | 71.4 | Adenine |
| `G4_GUANINE` | 2.2 | 75 | Guanine |
