#ifndef STACKINGACTION
#define STACKINGACTION

#include <G4UserStackingAction.hh>
#include <G4ClassificationOfNewTrack.hh>

class StackingAction : public G4UserStackingAction
{
public:
  StackingAction();
  virtual ~StackingAction();

  virtual void NewStage();
  virtual void PrepareNewEvent();
};

#endif
