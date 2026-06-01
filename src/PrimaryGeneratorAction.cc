#include "PrimaryGeneratorAction.hh"

#include <G4ParticleTable.hh>
#include <G4ParticleDefinition.hh>
#include <G4SystemOfUnits.hh>
#include <Randomize.hh>

PrimaryGeneratorAction::PrimaryGeneratorAction()
{
  fParticleGun = new G4ParticleGun(n_particle);
}

PrimaryGeneratorAction::~PrimaryGeneratorAction()
{
  delete fParticleGun;
}

void PrimaryGeneratorAction::GeneratePrimaries(G4Event *anEvent)
{
  // Particle type (PID), energy and momentum (velocity direction)
  fParticleGun->SetParticleDefinition(G4Gamma::GammaDefinition());
  fParticleGun->SetParticleMomentumDirection(G4ThreeVector(1, 0, 0));
  fParticleGun->SetParticleEnergy(10.0 * MeV);

  // Particle Source Position
  fParticleGun->SetParticlePosition(G4ThreeVector(0, 0, 0));
}
