#ifndef EVENTACTION
#define EVENTACTION

#include <G4UserEventAction.hh>

class RunAction;

class EventAction : public G4UserEventAction
{
public:
  EventAction(RunAction *runAction);
  virtual ~EventAction();

  virtual void BeginOfEventAction(const G4Event *);
  virtual void EndOfEventAction(const G4Event *);

private:
  RunAction *fRunAction;
};

#endif
