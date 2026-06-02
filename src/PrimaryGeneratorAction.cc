#include "PrimaryGeneratorAction.hh"

#include <G4ParticleTable.hh>
#include <G4ParticleDefinition.hh>
#include <G4SystemOfUnits.hh>
#include <Randomize.hh>

#include <cmath>
#include <cstdlib>

namespace {
  const G4double kSourceX = 330. * mm;
  const G4ThreeVector kBeamDir(-1., 0., 0.);
  const G4double kLinacEmax = 6.0 * MeV;
  const G4double kSpotHalfY = 10. * mm;
  const G4double kSpotHalfZ = 5. * mm;
}

PrimaryGeneratorAction::PrimaryGeneratorAction()
  : fParticleGun(new G4ParticleGun(1))
  , fGammaConfig("")
  , fProtonEnergy(-1.)
  , fNeutronEnergy(-1.)
{
  fParticleGun->SetParticleMomentumDirection(kBeamDir);
}

PrimaryGeneratorAction::~PrimaryGeneratorAction()
{
  delete fParticleGun;
}

void PrimaryGeneratorAction::SetGammaConfig(const G4String &config)
{
  fGammaConfig = config;
  fProtonEnergy = -1.;
  fNeutronEnergy = -1.;
}

void PrimaryGeneratorAction::SetProtonEnergy(G4double energy_mev)
{
  fProtonEnergy = energy_mev;
  fGammaConfig = "";
  fNeutronEnergy = -1.;
}

void PrimaryGeneratorAction::SetNeutronEnergy(G4double energy_ev)
{
  fNeutronEnergy = energy_ev;
  fGammaConfig = "";
  fProtonEnergy = -1.;
}

static G4double sample_co60_energy()
{
  return (G4UniformRand() < 0.5) ? 1.173 * MeV : 1.332 * MeV;
}

static G4double sample_linac_energy()
{
  auto spectrum = [](G4double e) -> G4double {
    return (1. - e / kLinacEmax) * e * std::exp(-e / (1.0 * MeV));
  };

  G4double e_max = 0.838 * MeV;
  G4double y_max = spectrum(e_max);

  for (;;) {
    G4double e = G4UniformRand() * kLinacEmax;
    if (e > 0. && G4UniformRand() * y_max < spectrum(e))
      return e;
  }
}

static G4ThreeVector beam_position()
{
  G4double dy = (G4UniformRand() * 2. - 1.) * kSpotHalfY;
  G4double dz = (G4UniformRand() * 2. - 1.) * kSpotHalfZ;
  return G4ThreeVector(kSourceX, dy, dz);
}

void PrimaryGeneratorAction::GeneratePrimaries(G4Event *anEvent)
{
  G4ThreeVector pos = beam_position();
  fParticleGun->SetParticlePosition(pos);

  if (!fGammaConfig.empty()) {
    auto *gamma = G4ParticleTable::GetParticleTable()->FindParticle("gamma");
    fParticleGun->SetParticleDefinition(gamma);

    G4double energy;
    if (fGammaConfig == "Co60")
      energy = sample_co60_energy();
    else if (fGammaConfig == "LINAC")
      energy = sample_linac_energy();
    else
      energy = std::atof(fGammaConfig.c_str()) * MeV;

    fParticleGun->SetParticleEnergy(energy);
    fParticleGun->GeneratePrimaryVertex(anEvent);
    return;
  }

  if (fProtonEnergy > 0.) {
    auto *proton = G4ParticleTable::GetParticleTable()->FindParticle("proton");
    fParticleGun->SetParticleDefinition(proton);
    fParticleGun->SetParticleEnergy(fProtonEnergy * MeV);
    fParticleGun->GeneratePrimaryVertex(anEvent);
    return;
  }

  if (fNeutronEnergy > 0.) {
    auto *neutron = G4ParticleTable::GetParticleTable()->FindParticle("neutron");
    fParticleGun->SetParticleDefinition(neutron);
    fParticleGun->SetParticleEnergy(fNeutronEnergy * eV);
    fParticleGun->GeneratePrimaryVertex(anEvent);
    return;
  }
}
