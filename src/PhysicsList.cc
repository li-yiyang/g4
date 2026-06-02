#include "PhysicsList.hh"

#include <G4DecayPhysics.hh>
#include <G4EmParameters.hh>
#include <G4EmStandardPhysics_option4.hh>
#include <G4HadronElasticPhysicsHP.hh>
#include <G4HadronPhysicsFTFP_BERT_HP.hh>
#include <G4IonPhysics.hh>
#include <G4StepLimiterPhysics.hh>
#include <G4StoppingPhysics.hh>
#include <G4SystemOfUnits.hh>

PhysicsList::PhysicsList() : G4VModularPhysicsList()
{
  G4int verbosity = 1;
  SetVerboseLevel(verbosity);

  RegisterPhysics(new G4EmStandardPhysics_option4(verbosity));
  RegisterPhysics(new G4HadronElasticPhysicsHP(verbosity));
  RegisterPhysics(new G4HadronPhysicsFTFP_BERT_HP(verbosity));
  RegisterPhysics(new G4StoppingPhysics(verbosity));
  RegisterPhysics(new G4IonPhysics(verbosity));
  RegisterPhysics(new G4DecayPhysics(verbosity));

  // Enforce G4UserLimits::SetMaxAllowedStep for all particles
  RegisterPhysics(new G4StepLimiterPhysics());

  // Reduce step function minimum from default 0.01mm to 1um
  G4EmParameters::Instance()->SetStepFunction(0.02, 0.001 * mm);
}

PhysicsList::~PhysicsList()
{
}

void PhysicsList::SetCuts()
{
  defaultCutValue = 0.1 * mm;
  SetCutsWithDefault();

  if (verboseLevel > 0) DumpCutValuesTable();
}
