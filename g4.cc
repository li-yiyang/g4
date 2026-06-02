#include "PhysicsList.hh"
#include "DetectorConstruction.hh"
#include "PrimaryGeneratorAction.hh"
#include "StackingAction.hh"
#include "SteppingAction.hh"
#include "RunAction.hh"
#include "EventAction.hh"

#include <G4RunManager.hh>
#include <G4UImanager.hh>
#include <G4VisExecutive.hh>
#include <G4UIExecutive.hh>

#include <G4VisManager.hh>
#include <G4String.hh>

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

void print_usage();

int main(int argc, char **argv)
{
  G4String gamma_config;
  G4double proton_energy = -1.;
  G4double neutron_energy = -1.;
  G4double boron_density = 0.;
  G4String boron_mode;
  int beam_count = 0;
  G4int user_seed = 0;
  bool seed_set = false;
  std::vector<char *> geant4_args;
  geant4_args.push_back(argv[0]);

  for (int i = 1; i < argc; ++i) {
    if (std::strcmp(argv[i], "--gamma") == 0 && i + 1 < argc) {
      gamma_config = argv[++i];
      beam_count++;
    } else if (std::strcmp(argv[i], "--proton") == 0 && i + 1 < argc) {
      proton_energy = std::atof(argv[++i]);
      beam_count++;
    } else if (std::strcmp(argv[i], "--neutron") == 0 && i + 1 < argc) {
      neutron_energy = std::atof(argv[++i]);
      beam_count++;
    } else if (std::strcmp(argv[i], "--density") == 0 && i + 1 < argc) {
      boron_density = std::atof(argv[++i]);
    } else if (std::strcmp(argv[i], "--bnct") == 0 && i + 1 < argc) {
      boron_mode = argv[++i];
    } else if (std::strcmp(argv[i], "--seed") == 0 && i + 1 < argc) {
      user_seed = std::atoi(argv[++i]);
      seed_set = true;
    } else if (std::strcmp(argv[i], "--help") == 0 || std::strcmp(argv[i], "-h") == 0) {
      print_usage();
      return 0;
    } else {
      geant4_args.push_back(argv[i]);
    }
  }

  if (beam_count > 1) {
    std::cerr << "Error: specify only one of --gamma, --proton, --neutron" << std::endl;
    return 1;
  }

  if ((boron_density > 0. || !boron_mode.empty()) && neutron_energy <= 0.) {
    std::cerr << "Error: --density/--bnct require --neutron" << std::endl;
    return 1;
  }

  G4int seed = seed_set ? user_seed : (G4int)time(NULL);
  G4Random::setTheSeed(seed);
  G4cout << "Random seed: " << seed << G4endl;

  G4RunManager *run_mana = new G4RunManager;

  auto *det_construction = new DetectorConstruction;
  if (!boron_mode.empty()) {
    if (boron_density <= 0.)
      boron_density = 2000.;
    det_construction->SetBoronConfig(boron_density, boron_mode);
  }
  run_mana->SetUserInitialization(det_construction);

  run_mana->SetUserInitialization(new PhysicsList);

  auto *gen_action = new PrimaryGeneratorAction;
  if (!gamma_config.empty())
    gen_action->SetGammaConfig(gamma_config);
  else if (proton_energy > 0.)
    gen_action->SetProtonEnergy(proton_energy);
  else if (neutron_energy > 0.)
    gen_action->SetNeutronEnergy(neutron_energy);
  run_mana->SetUserAction(gen_action);

  RunAction *run_act = new RunAction();
  run_mana->SetUserAction(run_act);
  run_mana->SetUserAction(new EventAction(run_act));

  run_mana->SetUserAction(new StackingAction);
  run_mana->SetUserAction(new SteppingAction(run_act));

  run_mana->Initialize();
  G4UImanager *UI = G4UImanager::GetUIpointer();

  G4VisManager *vis_mana = nullptr;
  G4UIExecutive *ui = nullptr;

  bool has_macro = (geant4_args.size() > 1);

  if (!has_macro) {
    vis_mana = new G4VisExecutive;
    vis_mana->Initialize();
    int g4_argc = (int)geant4_args.size();
    ui = new G4UIExecutive(g4_argc, geant4_args.data());
    UI->ApplyCommand("/vis/open");
    UI->ApplyCommand("/vis/drawVolume");
    UI->ApplyCommand("/vis/scene/add/volume");
    UI->ApplyCommand("/vis/scene/add/trajectories");
    UI->ApplyCommand("/vis/scene/add/hits");
    ui->SessionStart();
    delete ui;
  } else {
    UI->ApplyCommand((G4String)("/control/execute ") + (G4String)(geant4_args[1]));
  }

  delete vis_mana;
  delete run_mana;
  return 0;
}

void print_usage()
{
  std::cout
    << "Usage: g4 [OPTIONS] [macro.mac]"                                   << std::endl
    << ""                                                                   << std::endl
    << "Options:"                                                           << std::endl
    << "  --gamma <config>   Gamma beam: Co60 | LINAC | <energy_MeV>"       << std::endl
    << "  --proton <energy>  Proton beam: energy in MeV"                    << std::endl
    << "  --neutron <energy> Neutron beam: energy in eV"                    << std::endl
    << "  --bnct <mode>      BNCT boron mode: uniform | shell (with --neutron)" << std::endl
    << "  --density <ppm>    Boron-10 concentration in ppm (default: 2000 with --bnct)" << std::endl
    << "  --seed <int>       Random seed for reproducibility"               << std::endl
    << "  -h, --help         Show this help"                                << std::endl
    << ""                                                                   << std::endl
    << "Examples:"                                                          << std::endl
    << "  g4 --gamma Co60  run.mac                   Co-60 gamma beam"      << std::endl
    << "  g4 --proton 80   run.mac                   80 MeV proton (Bragg peak in tumor)"  << std::endl
    << "  g4 --neutron 0.5 --bnct uniform run.mac          BNCT uniform (2000 ppm default)" << std::endl
    << "  g4 --neutron 0.5 --bnct shell --density 5000 run.mac    BNCT shell 5000 ppm" << std::endl;
}
