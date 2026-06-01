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
#include <iostream>

void print_usage ();

int main (int argc, char **argv) {
  // Geant 4 Initialization
  // Note:
  // it is advised to make seed as configurable command line
  // argument for reproduce the simulation.
  int seed = time(NULL);
  G4Random::setTheSeed(seed);

  G4RunManager *run_mana = new G4RunManager;
  run_mana->SetUserInitialization(new DetectorConstruction);
  run_mana->SetUserInitialization(new PhysicsList);
  run_mana->SetUserAction(new PrimaryGeneratorAction);

  RunAction *run_act = new RunAction();
  run_mana->SetUserAction(run_act);
  run_mana->SetUserAction(new EventAction(run_act));

  run_mana->SetUserAction(new StackingAction);
  run_mana->SetUserAction(new SteppingAction(run_act));

  run_mana->Initialize();
  G4UImanager *UI = G4UImanager::GetUIpointer();

  // Parsing ARGV (command line arguments), see `print_usage`.
  G4VisManager *vis_mana = nullptr;
  G4UIExecutive *ui = nullptr;

  switch (argc) {
  case 1: // GUI mode
    vis_mana = new G4VisExecutive;
    vis_mana->Initialize();
    ui = new G4UIExecutive(argc, argv);
    UI->ApplyCommand("/vis/open");
    UI->ApplyCommand("/vis/drawVolume");
    UI->ApplyCommand("/vis/scene/add/volume");
    UI->ApplyCommand("/vis/scene/add/trajectories");
    UI->ApplyCommand("/vis/scene/add/hits");
    ui->SessionStart();
    delete ui;
    break;
  case 2: // headless batch mode
    UI->ApplyCommand((G4String)("/control/execute ") + (G4String)(argv[1]));
    break;
  default:
    print_usage();
    exit(-1);
  }

  delete vis_mana;
  delete run_mana;
  return 0;
}

void print_usage () {
  std::cout << "Usage:"                                        << std::endl
            << "  g4 [command.mac]"                            << std::endl
            << ""                                              << std::endl
            << " + command.mac: optional .mac file"            << std::endl
            << "   if not given, raise GUI panel;"             << std::endl
            << "   otherwise, execute .mac file in batch mode" << std::endl;
}
