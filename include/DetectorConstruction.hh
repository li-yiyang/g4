#ifndef DETECTORCONSTRUCTION
#define DETECTORCONSTRUCTION

#include <G4VUserDetectorConstruction.hh>
#include <G4LogicalVolume.hh>
#include <G4String.hh>
#include <G4ThreeVector.hh>
#include <G4VPhysicalVolume.hh>

class DetectorConstruction : public G4VUserDetectorConstruction
{
public:
  DetectorConstruction();
  ~DetectorConstruction();

  G4VPhysicalVolume *Construct() override;
  void ConstructSDandField() override;

  void SetBoronConfig(G4double density_ppm, const G4String &mode);

  G4VPhysicalVolume *GetPhantomPhys() const { return phys_phantom_; }
  G4VPhysicalVolume *GetTumorPhys() const { return phys_tumor_; }
  G4VPhysicalVolume *GetNormalFPhys() const { return phys_normal_f_; }
  G4VPhysicalVolume *GetNormalBPhys() const { return phys_normal_b_; }

  G4bool IsBoronShell() const { return fBoronMode == "shell"; }
  G4bool IsBoronUniform() const { return fBoronMode == "uniform"; }
  G4bool HasBoron() const { return !fBoronMode.empty(); }

  G4ThreeVector GetEffectiveRegionCenter() const;
  G4double GetBoronDensityPpm() const { return fBoronDensityPpm; }

private:
  G4LogicalVolume *logic_tumor_;
  G4LogicalVolume *logic_normal_back_;

  G4VPhysicalVolume *phys_phantom_;
  G4VPhysicalVolume *phys_tumor_;
  G4VPhysicalVolume *phys_normal_f_;
  G4VPhysicalVolume *phys_normal_b_;

  G4double fBoronDensityPpm;
  G4String fBoronMode;
};

#endif
