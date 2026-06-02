#include "SteppingAction.hh"
#include "RunAction.hh"

#include <G4AnalysisManager.hh>
#include <G4Step.hh>
#include <G4SystemOfUnits.hh>

SteppingAction::SteppingAction(RunAction *runAction)
  : fRunAction(runAction)
{
}

SteppingAction::~SteppingAction()
{
}

void SteppingAction::UserSteppingAction(const G4Step *aStep)
{
  G4double edep = aStep->GetTotalEnergyDeposit();
  if (edep <= 0.) return;

  const G4String &vol = aStep->GetPreStepPoint()->GetPhysicalVolume()->GetName();
  if (vol != "Phantom" && vol != "Tumor" && vol != "NormalF" && vol != "NormalB")
    return;

  G4double x_mm = aStep->GetPreStepPoint()->GetPosition().x() / mm;
  G4AnalysisManager::Instance()->FillH1(0, x_mm, edep / MeV);
}
