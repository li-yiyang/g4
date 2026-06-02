#ifndef PRIMARYGENERATORACTION
#define PRIMARYGENERATORACTION

#include <G4VUserPrimaryGeneratorAction.hh>
#include <G4ParticleGun.hh>
#include <G4String.hh>

class PrimaryGeneratorAction : public G4VUserPrimaryGeneratorAction
{
public:
  PrimaryGeneratorAction();
  virtual ~PrimaryGeneratorAction();

  virtual void GeneratePrimaries(G4Event *anEvent);

  void SetGammaConfig(const G4String &config);
  void SetProtonEnergy(G4double energy_mev);
  void SetNeutronEnergy(G4double energy_ev);

private:
  G4ParticleGun *fParticleGun;
  G4String fGammaConfig;
  G4double fProtonEnergy;
  G4double fNeutronEnergy;
};

#endif
