#include "G4RunManager.hh"
#include "G4UImanager.hh"
#include "G4VisExecutive.hh"

#include "PhysicsList.hh"
#include "DetectorConstruction.hh"
#include "PrimaryGeneratorAction.hh"
#include "StackingAction.hh"
#include "SteppingAction.hh"
#include "RunAction.hh"
#include "EventAction.hh"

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
  switch (argc) {
  case 1: // GUI mode
    G4VisManager *vis_mana = new G4VisExecutive;
    vis_mana->Initialize();
    G4UIExecutive *ui = new G4UIExecutive(argc, argv);
    ui->SessionStart();
    delete ui;
    break;
  case 2: // headless batch mode
    G4String cmd_mac = argv[1];
    G4String command = "/control/execute ";
    UI->ApplyCommand(command + cmd_mac);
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
