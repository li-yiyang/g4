#ifndef DETECTORCONSTRUCTION
#define DETECTORCONSTRUCTION

#include <G4VUserDetectorConstruction.hh>
#include <G4Material.hh>
#include <G4LogicalVolume.hh>
#include <G4String.hh>

class G4GenericMessenger;

class DetectorConstruction : public G4VUserDetectorConstruction
{
public:
  DetectorConstruction();
  ~DetectorConstruction();

  G4VPhysicalVolume *Construct();

private:
};

#endif
