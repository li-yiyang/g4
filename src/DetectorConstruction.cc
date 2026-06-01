#include "DetectorConstruction.hh"

// Geometry
#include <G4SystemOfUnits.hh>
#include <G4Box.hh>
#include <G4Tubs.hh>
#include <G4Sphere.hh>

#include <G4LogicalVolume.hh>
#include <G4PVPlacement.hh>

// Materials
#include <G4NistManager.hh>
#include <G4Element.hh>

DetectorConstruction::DetectorConstruction()
{
}

DetectorConstruction::~DetectorConstruction()
{
}

G4VPhysicalVolume *DetectorConstruction::Construct()
{
  G4NistManager *nist_mana = G4NistManager::Instance();

  G4Material *mat_air = nist_mana->FindOrBuildMaterial("G4_MAT_AIR");

  G4double world_half = 0.5 * m;
  G4Box *solid_world = new G4Box("World", world_half, world_half, world_half);
  G4LogicalVolume *logic_world = new G4LogicalVolume(solid_world, mat_air, "World");
  G4VPhysicalVolume *phys_world = new G4PVPlacement(0, G4ThreeVector(), logic_world, "World", 0, false, 0);

  // Detector geometry and materials

  return phys_world;
}
