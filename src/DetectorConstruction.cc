#include "DetectorConstruction.hh"

#include <G4Box.hh>
#include <G4Colour.hh>
#include <G4Element.hh>
#include <G4Isotope.hh>
#include <G4LogicalVolume.hh>
#include <G4MultiUnion.hh>
#include <G4NistManager.hh>
#include <G4Orb.hh>
#include <G4PVPlacement.hh>
#include <G4PSEnergyDeposit3D.hh>
#include <G4RotationMatrix.hh>
#include <G4ScoringBox.hh>
#include <G4ScoringManager.hh>
#include <G4SystemOfUnits.hh>
#include <G4Transform3D.hh>
#include <G4Tubs.hh>
#include <G4UserLimits.hh>
#include <G4VisAttributes.hh>

#include <cmath>

DetectorConstruction::DetectorConstruction()
  : logic_tumor_(nullptr)
  , logic_normal_back_(nullptr)
  , phys_phantom_(nullptr)
  , phys_tumor_(nullptr)
  , phys_normal_f_(nullptr)
  , phys_normal_b_(nullptr)
  , fBoronDensityPpm(0.)
  , fBoronMode("")
{
}

DetectorConstruction::~DetectorConstruction() {}

void DetectorConstruction::SetBoronConfig(G4double d, const G4String &m)
{
  fBoronDensityPpm = d;
  fBoronMode = m;
}

G4VPhysicalVolume *DetectorConstruction::Construct()
{
  G4NistManager *nist = G4NistManager::Instance();
  G4Material *mat_air    = nist->FindOrBuildMaterial("G4_AIR");
  G4Material *mat_tissue = nist->FindOrBuildMaterial("G4_TISSUE_SOFT_ICRP");

  auto *solid_world = new G4Box("World", 1000.*mm, 500.*mm, 1500.*mm);
  auto *logic_world = new G4LogicalVolume(solid_world, mat_air, "World");
  logic_world->SetVisAttributes(G4VisAttributes(G4Colour(0.9,0.9,0.9,0.2)));
  auto *phys_world = new G4PVPlacement(nullptr, G4ThreeVector(), logic_world,
                                        "World", nullptr, false, 0);

  G4double bhx=130.*mm, bhy=60.*mm, bhz=250.*mm;
  G4double nr=50.*mm, nhz=45.*mm, hr=90.*mm;
  G4double lr=55.*mm, lhz=410.*mm;

  auto *solid_body = new G4Box("Body", bhx, bhy, bhz);
  auto *solid_neck = new G4Tubs("Neck", 0., nr, nhz, 0., 360.*deg);
  auto *solid_head = new G4Orb("Head", hr);
  auto *solid_leg  = new G4Tubs("Leg",  0., lr, lhz, 0., 360.*deg);

  G4double hoff = std::sqrt(hr*hr - nr*nr);
  G4double n_z = bhz + nhz, h_z = n_z + nhz + hoff;
  G4double l_z = -bhz - lhz, lx = 75.*mm;

  auto *solid_phantom = new G4MultiUnion("Phantom");
  solid_phantom->AddNode(*solid_body, G4Transform3D(G4RotationMatrix(), G4ThreeVector(0.,0.,0.)));
  solid_phantom->AddNode(*solid_neck, G4Transform3D(G4RotationMatrix(), G4ThreeVector(0.,0.,n_z)));
  solid_phantom->AddNode(*solid_head, G4Transform3D(G4RotationMatrix(), G4ThreeVector(0.,0.,h_z)));
  solid_phantom->AddNode(*solid_leg,  G4Transform3D(G4RotationMatrix(), G4ThreeVector(-lx,0.,l_z)));
  solid_phantom->AddNode(*solid_leg,  G4Transform3D(G4RotationMatrix(), G4ThreeVector(+lx,0.,l_z)));
  solid_phantom->Voxelize();

  auto *logic_phantom = new G4LogicalVolume(solid_phantom, mat_tissue, "Phantom");
  logic_phantom->SetVisAttributes(G4VisAttributes(G4Colour(0.8,0.7,0.5,0.4)));
  phys_phantom_ = new G4PVPlacement(nullptr, G4ThreeVector(), logic_phantom,
                                    "Phantom", logic_world, false, 0);

  // Tumor 20x10x10 mm at (80,0,0)
  G4double thx=10.*mm, thy=5.*mm, thz=5.*mm;
  G4ThreeVector tpos(80.*mm, 0., 0.);

  G4Material *mat_tumor = mat_tissue;
  if (HasBoron()) {
    auto *iso = new G4Isotope("B10", 5, 10, 10.0129*g/mole);
    auto *elem = new G4Element("EnrB10", "B10", 1);
    elem->AddIsotope(iso, 100.*perCent);
    G4double frac = fBoronDensityPpm * 1e-6;
    mat_tumor = new G4Material("Tumor_B", mat_tissue->GetDensity(),
                                mat_tissue->GetNumberOfElements() + 1, kStateSolid);
    for (size_t i = 0; i < mat_tissue->GetNumberOfElements(); ++i)
      mat_tumor->AddElement(const_cast<G4Element*>(mat_tissue->GetElement(i)),
                              mat_tissue->GetFractionVector()[i]);
    mat_tumor->AddElement(elem, frac);
  }

  auto *solid_tumor = new G4Box("Tumor", thx, thy, thz);
  logic_tumor_ = new G4LogicalVolume(solid_tumor, mat_tumor, "Tumor");
  logic_tumor_->SetVisAttributes(G4VisAttributes(G4Colour::Red()));
  logic_tumor_->SetUserLimits(new G4UserLimits(5.*um));
  phys_tumor_ = new G4PVPlacement(nullptr, tpos, logic_tumor_,
                                  "Tumor", logic_phantom, false, 0);

  // Normal tissue envelopes
  G4double ehx=15.*mm, ehy=thy, ehz=thz;
  G4double fcx = tpos.x() + thx + ehx;
  G4double bcx = tpos.x() - thx - ehx;

  auto *solid_env = new G4Box("NormalEnv", ehx, ehy, ehz);
  auto *logic_env_front = new G4LogicalVolume(solid_env, mat_tissue, "NormalFront");
  logic_env_front->SetVisAttributes(G4VisAttributes(G4Colour(0.,1.,0.,0.4)));
  logic_env_front->SetUserLimits(new G4UserLimits(5.*um));
  phys_normal_f_ = new G4PVPlacement(nullptr, G4ThreeVector(fcx,0.,0.),
                                     logic_env_front,
                                     "NormalF", logic_phantom, false, 0);

  auto *solid_env2 = new G4Box("NormalEnv2", ehx, ehy, ehz);
  logic_normal_back_ = new G4LogicalVolume(solid_env2, mat_tissue, "NormalBack");
  logic_normal_back_->SetVisAttributes(G4VisAttributes(G4Colour(0.,1.,0.,0.4)));
  logic_normal_back_->SetUserLimits(new G4UserLimits(5.*um));
  phys_normal_b_ = new G4PVPlacement(nullptr, G4ThreeVector(bcx,0.,0.),
                                     logic_normal_back_,
                                     "NormalB", logic_phantom, false, 1);

  return phys_world;
}

void DetectorConstruction::ConstructSDandField()
{
  G4ScoringManager *sm = G4ScoringManager::GetScoringManager();
  sm->SetVerboseLevel(1);

  G4double thx=10.*mm, thy=5.*mm, thz=5.*mm;
  G4ThreeVector tpos(80.*mm, 0., 0.);
  G4double ehx=15.*mm, ehy=thy, ehz=thz;
  G4double fcx = tpos.x() + thx + ehx;
  G4double bcx = tpos.x() - thx - ehx;

  G4double voxel_mm = 0.5;

  // Tumor mesh (20x10x10 mm)
  {
    auto *mesh = new G4ScoringBox("TumorMesh");
    G4double sz[3] = {thx, thy, thz};
    mesh->SetSize(sz);
    G4double pos[3] = {tpos.x(), tpos.y(), tpos.z()};
    mesh->SetCenterPosition(pos);
    G4int seg[3] = {
      (G4int)(2 * thx / mm / voxel_mm),
      (G4int)(2 * thy / mm / voxel_mm),
      (G4int)(2 * thz / mm / voxel_mm)
    };
    mesh->SetNumberOfSegments(seg);
    mesh->SetPrimitiveScorer(new G4PSEnergyDeposit3D("eDep"));
    sm->RegisterScoringMesh(mesh);
  }

  // Normal front mesh (30x10x10 mm)
  {
    auto *mesh = new G4ScoringBox("NormalFrontMesh");
    G4double sz[3] = {ehx, ehy, ehz};
    mesh->SetSize(sz);
    G4double pos[3] = {fcx, 0., 0.};
    mesh->SetCenterPosition(pos);
    G4int seg[3] = {
      (G4int)(2 * ehx / mm / voxel_mm),
      (G4int)(2 * ehy / mm / voxel_mm),
      (G4int)(2 * ehz / mm / voxel_mm)
    };
    mesh->SetNumberOfSegments(seg);
    mesh->SetPrimitiveScorer(new G4PSEnergyDeposit3D("eDep"));
    sm->RegisterScoringMesh(mesh);
  }

  // Normal back mesh (30x10x10 mm)
  {
    auto *mesh = new G4ScoringBox("NormalBackMesh");
    G4double sz[3] = {ehx, ehy, ehz};
    mesh->SetSize(sz);
    G4double pos[3] = {bcx, 0., 0.};
    mesh->SetCenterPosition(pos);
    G4int seg[3] = {
      (G4int)(2 * ehx / mm / voxel_mm),
      (G4int)(2 * ehy / mm / voxel_mm),
      (G4int)(2 * ehz / mm / voxel_mm)
    };
    mesh->SetNumberOfSegments(seg);
    mesh->SetPrimitiveScorer(new G4PSEnergyDeposit3D("eDep"));
    sm->RegisterScoringMesh(mesh);
  }
}

G4ThreeVector DetectorConstruction::GetEffectiveRegionCenter() const
{
  return G4ThreeVector(80.*mm, 0., 0.);
}
