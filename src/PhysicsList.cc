#include "PhysicsList.hh"

#include <G4EmStandardPhysics_option4.hh>

PhysicsList::PhysicsList() : G4VModularPhysicsList()
{
  G4int verbosity = 1;
  SetVerboseLevel(verbosity);

  // EM: gamma, e-/e+, ionization, bremsstrahlung, Compton, photoelectric
  RegisterPhysics(new G4EmStandardPhysics_option4(verbosity));

  // PhysicsList...
}

PhysicsList::~PhysicsList()
{
}

void PhysicsList::SetCuts()
{
  SetCutsWithDefault();
}
