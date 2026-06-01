# Geant4 Materials — API Reference

See also: <https://geant4-userdoc.web.cern.ch/UsersGuides/ForApplicationDeveloper/html/Detector/material.html>

---

## Class Hierarchy

```
G4Isotope → G4Element → G4Material
```

- **G4Isotope**: atomic number (Z), number of nucleons (N), mass per mole.
- **G4Element**: effective Z, effective N, effective mass per mole, list of isotopes + abundances.
- **G4Material**: density, state, temperature, pressure, list of elements + mass fractions, macroscopic properties (radiation length, dE/dx, etc.).

All instances are auto-registered in static tables (`G4IsotopeTable`, `G4ElementTable`, `G4MaterialTable`) and deallocated by Geant4 at end of job — user must NOT delete them.

---

## G4Isotope

```cpp
G4Isotope(const G4String& name,
          G4int z,          // atomic number
          G4int n,          // number of nucleons
          G4double a);      // mass of a mole
```

```cpp
auto* iso_u235 = new G4Isotope("U235", 92, 235, 235.0439299 * g / mole);
auto* iso_u238 = new G4Isotope("U238", 92, 238, 238.0507882 * g / mole);
```

---

## G4Element

### From effective numbers (simple element)

```cpp
G4Element(const G4String& name,
          const G4String& symbol,
          G4double z,          // effective atomic number
          G4double a);         // effective mass of a mole
```

```cpp
auto* elem_h = new G4Element("Hydrogen", "H", 1., 1.01 * g / mole);
auto* elem_c = new G4Element("Carbon",   "C", 6., 12.01 * g / mole);
auto* elem_o = new G4Element("Oxygen",   "O", 8., 16.00 * g / mole);
auto* elem_fe = new G4Element("Iron",    "Fe", 26., 55.85 * g / mole);
auto* elem_pb = new G4Element("Lead",    "Pb", 82., 207.20 * g / mole);
```

### From isotopes (enriched element)

```cpp
G4Element(const G4String& name,
          const G4String& symbol,
          G4int nComponents);  // number of isotopes

void AddIsotope(G4Isotope* isotope, G4double abundance);
// abundance in relative abundance (number of atoms per volume)
// At the last AddIsotope call, system auto-computes effective Z, N, and molar mass.
```

```cpp
auto* elem_b_enriched = new G4Element("EnrichedBoron", "B", 2);
elem_b_enriched->AddIsotope(iso_b10, 96. * perCent);
elem_b_enriched->AddIsotope(iso_b11,  4. * perCent);
```

### From NIST database

```cpp
auto* elem_h = G4NistManager::Instance()->FindOrBuildElement("H");   // by symbol
auto* elem_pb = G4NistManager::Instance()->FindOrBuildElement(82);   // by atomic number
```

---

## G4Material

### Constructor 1: Simple material from effective numbers

```cpp
G4Material(const G4String& name,
           G4double z,                // effective atomic number
           G4double a,                // effective mass of a mole
           G4double density,          // e.g. 2.700*g/cm3
           G4State state = kStateSolid,
           G4double temperature = STP_Temperature,
           G4double pressure = STP_Pressure);
```

```cpp
auto* mat_aluminum = new G4Material("Aluminum", 13., 26.98 * g / mole,
                                    2.700 * g / cm3);
auto* mat_copper   = new G4Material("Copper",   29., 63.55 * g / mole,
                                    8.960 * g / cm3);
```

### Constructor 2: Compound/mixture from elements

```cpp
G4Material(const G4String& name,
           G4double density,
           G4int nComponents,    // number of elements/materials
           G4State state = kStateSolid,
           G4double temperature = STP_Temperature,
           G4double pressure = STP_Pressure);

// Add by atom count (molecular formula):
void AddElement(G4Element* element, G4int nAtoms);

// Add by mass fraction:
void AddElement(G4Element* element, G4double fraction);

// Add another material as a component:
void AddMaterial(G4Material* material, G4double fraction);
```

```cpp
// By atom count — H₂O
auto* mat_water = new G4Material("Water", 1.000 * g / cm3, 2);
mat_water->AddElement(elem_h, 2);
mat_water->AddElement(elem_o, 1);

// By mass fraction
auto* mat_air = new G4Material("Air", 1.290 * mg / cm3, 2);
mat_air->AddElement(elem_n, 0.7);
mat_air->AddElement(elem_o, 0.3);

// Mixture of materials + elements (Aerogel)
auto* mat_aerogel = new G4Material("Aerogel", 0.200 * g / cm3, 3);
mat_aerogel->AddMaterial(mat_sio2, 62.5 * perCent);
mat_aerogel->AddMaterial(mat_h2o,  37.4 * perCent);
mat_aerogel->AddElement(elem_c,    0.1 * perCent);
```

### Gas at non-STP

```cpp
auto* mat_steam = new G4Material("Steam", 0.3 * mg / cm3, 1,
                                  kStateGas, 500. * kelvin, 2. * atmosphere);
mat_steam->AddMaterial(mat_water, 1.0);
```

State constants: `kStateSolid`, `kStateLiquid`, `kStateGas`.
Default threshold for auto-detecting gas: density < 10 mg/cm³.

---

## G4NistManager

```cpp
auto* nist = G4NistManager::Instance();

// Find/build element
auto* elem_h  = nist->FindOrBuildElement("H");
auto* elem_pb = nist->FindOrBuildElement(82);

// Find/build NIST material
auto* mat_water   = nist->FindOrBuildMaterial("G4_WATER");
auto* mat_air     = nist->FindOrBuildMaterial("G4_AIR");
auto* mat_lead    = nist->FindOrBuildMaterial("G4_Pb");
auto* mat_vacuum  = nist->FindOrBuildMaterial("G4_Galactic");
auto* mat_scint   = nist->FindOrBuildMaterial("G4_PLASTIC_SC_VINYLTOLUENE");
auto* mat_sio2    = nist->FindOrBuildMaterial("G4_SILICON_DIOXIDE");

// Gas at non-STP from NIST
auto* mat_cold_ar = nist->ConstructNewGasMaterial(
    "ColdAr", "G4_Ar", 120. * kelvin, 0.5 * atmosphere);

// Listing
nist->ListMaterials("all");  // or "G4_" prefix
nist->SetVerbose(1);
```

### Common NIST Material Names

| Name | Description |
|------|-------------|
| `G4_AIR` | Air (STP) |
| `G4_WATER` | Water |
| `G4_Galactic` | Vacuum (extremely low density) |
| `G4_Pb` | Lead |
| `G4_Al` | Aluminum |
| `G4_Cu` | Copper |
| `G4_Fe` | Iron |
| `G4_W` | Tungsten |
| `G4_Si` | Silicon |
| `G4_C` | Carbon (graphite) |
| `G4_PLASTIC_SC_VINYLTOLUENE` | Plastic scintillator |
| `G4_SILICON_DIOXIDE` | SiO₂ (quartz) |
| `G4_PbWO4` | Lead tungstate |
| `G4_lAr` | Liquid argon |
| `G4_GLASS_PLATE` | Glass |
| `G4_CONCRETE` | Concrete |
| `G4_BONE_COMPACT_ICRU` | Bone |
| `G4_TISSUE_SOFT_ICRP` | Soft tissue |
| `G4_POLYETHYLENE` | Polyethylene |
| `G4_PLEXIGLASS` | PMMA / acrylic |

---

## Modifying NIST Materials

### Doping (add trace element)

```cpp
auto* mat_base = G4NistManager::Instance()->FindOrBuildMaterial(
    "G4_PLASTIC_SC_VINYLTOLUENE");

auto* mat_doped = new G4Material("DopedScint",
    mat_base->GetDensity(),
    mat_base->GetNumberOfElements() + 1);

for (size_t i = 0; i < mat_base->GetNumberOfElements(); ++i) {
    mat_doped->AddElement(mat_base->GetElement(i),
                          mat_base->GetFractionVector()[i]);
}

auto* elem_ce = G4NistManager::Instance()->FindOrBuildElement("Ce");
mat_doped->AddElement(elem_ce, 0.001);  // 0.1% by mass
```

### Gas at different conditions

```cpp
auto* mat_cold_ar = G4NistManager::Instance()->ConstructNewGasMaterial(
    "ColdAr", "G4_Ar", 120. * kelvin, 0.5 * atmosphere);
```
