#ifndef STEPPINGACTION
#define STEPPINGACTION

#include <G4UserSteppingAction.hh>

class RunAction;

class SteppingAction : public G4UserSteppingAction
{
public:
  SteppingAction(RunAction *runAction);
  virtual ~SteppingAction();

  virtual void UserSteppingAction(const G4Step *aStep);

private:
  RunAction *fRunAction;
};

#endif
