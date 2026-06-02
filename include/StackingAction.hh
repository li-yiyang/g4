#ifndef STACKINGACTION
#define STACKINGACTION

#include <G4UserStackingAction.hh>
#include <G4ClassificationOfNewTrack.hh>
#include <G4ThreeVector.hh>

class StackingAction : public G4UserStackingAction
{
public:
  StackingAction();
  virtual ~StackingAction();

  virtual G4ClassificationOfNewTrack ClassifyNewTrack(const G4Track *aTrack);
  virtual void NewStage();
  virtual void PrepareNewEvent();

private:
  G4ThreeVector fRegionCenter;
  G4double fRegionRadius;
};

#endif
