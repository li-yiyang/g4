#include "RunAction.hh"

#include <G4AnalysisManager.hh>
#include <G4Run.hh>
#include <G4ScoringManager.hh>
#include <G4SystemOfUnits.hh>
#include <G4THitsMap.hh>
#include <G4StatDouble.hh>
#include <G4VScoringMesh.hh>

RunAction::RunAction()
{
  auto *am = G4AnalysisManager::Instance();
  am->SetVerboseLevel(1);

  am->CreateH3("tumor_edep3d", "Tumor 3D energy deposit",
               40, 70., 90., 20, -5., 5., 20, -5., 5., "mm", "mm", "mm", "MeV");
  am->CreateH3("normalf_edep3d", "Normal front 3D energy deposit",
               60, 90., 120., 20, -5., 5., 20, -5., 5., "mm", "mm", "mm", "MeV");
  am->CreateH3("normalb_edep3d", "Normal back 3D energy deposit",
               60, 40., 70., 20, -5., 5., 20, -5., 5., "mm", "mm", "mm", "MeV");

  am->CreateH1("depth_dose", "Energy deposit vs depth", 260, -130., 130., "mm");
}

RunAction::~RunAction() {}

void RunAction::BeginOfRunAction(const G4Run *)
{
  auto *am = G4AnalysisManager::Instance();
  am->OpenFile("g4out.root");
}

static void fill_h3_from_mesh(G4ScoringManager *sm, const G4String &meshName, G4int h3id)
{
  auto *mesh = sm->FindMesh(meshName);
  if (!mesh) return;

  G4int nSeg[3];
  mesh->GetNumberOfSegments(nSeg);
  G4ThreeVector size = mesh->GetSize();
  G4ThreeVector center = mesh->GetTranslation();

  G4double dx = 2.0 * size.x() / nSeg[0];
  G4double dy = 2.0 * size.y() / nSeg[1];
  G4double dz = 2.0 * size.z() / nSeg[2];

  G4double x0 = center.x() - size.x();
  G4double y0 = center.y() - size.y();
  G4double z0 = center.z() - size.z();

  auto scoreMap = mesh->GetScoreMap();
  auto *am = G4AnalysisManager::Instance();

  for (auto &[psName, runScore] : scoreMap) {
    auto *rawMap = runScore->GetMap();
    if (!rawMap) continue;

    for (auto &[idx, stat] : *rawMap) {
      G4double edep = stat->sum_wx();
      if (edep <= 0.) continue;

      G4int iz = idx % nSeg[2];
      G4int iy = (idx / nSeg[2]) % nSeg[1];
      G4int ix = idx / (nSeg[1] * nSeg[2]);

      G4double x = (x0 + (ix + 0.5) * dx) / mm;
      G4double y = (y0 + (iy + 0.5) * dy) / mm;
      G4double z = (z0 + (iz + 0.5) * dz) / mm;

      am->FillH3(h3id, x, y, z, edep / MeV);
    }
  }
}

void RunAction::EndOfRunAction(const G4Run *)
{
  auto *sm = G4ScoringManager::GetScoringManager();
  fill_h3_from_mesh(sm, "TumorMesh", 0);
  fill_h3_from_mesh(sm, "NormalFrontMesh", 1);
  fill_h3_from_mesh(sm, "NormalBackMesh", 2);

  auto *am = G4AnalysisManager::Instance();
  am->Write();
  am->CloseFile();
}
