#include "StackingAction.hh"

StackingAction::StackingAction()
{
}

StackingAction::~StackingAction()
{
}

G4ClassificationOfNewTrack StackingAction::ClassifyNewTrack(const G4Track *)
{
  return fUrgent;
}

void StackingAction::NewStage()
{
}

void StackingAction::PrepareNewEvent()
{
}
