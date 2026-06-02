#include "StackingAction.hh"

#include <G4SystemOfUnits.hh>
#include <G4Track.hh>

StackingAction::StackingAction()
{
  fRegionCenter = G4ThreeVector(80.*mm, 0., 0.);
  fRegionRadius = 250.*mm;
}

StackingAction::~StackingAction()
{
}

G4ClassificationOfNewTrack StackingAction::ClassifyNewTrack(const G4Track *aTrack)
{
  G4ThreeVector pos = aTrack->GetPosition();
  G4ThreeVector dir = aTrack->GetMomentumDirection();
  G4ThreeVector to_center = fRegionCenter - pos;
  G4double dist = to_center.mag();

  if (dist > fRegionRadius && dir.dot(to_center) <= 0.)
    return fKill;

  return fUrgent;
}

void StackingAction::NewStage()
{
}

void StackingAction::PrepareNewEvent()
{
}
