//
// main.cc
//
// Entry point for the pERDI simulation. This file only wires together the
// three mandatory user-initialization classes and starts a run session -
// all real geometry/physics/scoring logic lives in those classes.
//
// NOTE: written first as the top-down "contract" for the project. It will
// not compile until DetectorConstruction.hh, PhysicsList.hh, and
// ActionInitialization.hh exist (built next, in that order).
//

#include "DetectorConstruction.hh"
#include "PhysicsList.hh"
#include "ActionInitialization.hh"

#include "G4RunManagerFactory.hh"
#include "G4UImanager.hh"
#include "G4VisManager.hh"
#include "G4VisExecutive.hh"
#include "G4UIExecutive.hh"
#include "Randomize.hh"

#include <ctime>

int main(int argc, char** argv)
{
  // If no macro is given on the command line, drop into an interactive
  // session instead of batch mode.
  G4UIExecutive* ui = nullptr;
  if (argc == 1) {
    ui = new G4UIExecutive(argc, argv);
  }

  // Seed the RNG. For reproducible calibration/imaging runs, replace this
  // with a fixed seed passed on the command line.
  G4Random::setTheSeed(std::time(nullptr));

  // Construct the run manager. G4RunManagerType::Default resolves to MT if
  // Geant4 was built with multithreading support, serial otherwise.
  auto* runManager = G4RunManagerFactory::CreateRunManager(G4RunManagerType::Default);

  // Mandatory user initialization classes
  runManager->SetUserInitialization(new DetectorConstruction());
  runManager->SetUserInitialization(new PhysicsList());
  runManager->SetUserInitialization(new ActionInitialization());

  // Visualization manager - only exercised by interactive/vis macros
  auto* visManager = new G4VisExecutive();
  visManager->Initialize();

  G4UImanager* UImanager = G4UImanager::GetUIpointer();

  if (ui) {
    // Interactive mode
    UImanager->ApplyCommand("/control/execute macros/vis.mac");
    ui->SessionStart();
    delete ui;
  }
  else {
    // Batch mode: macro file given as argv[1]
    G4String command = "/control/execute ";
    G4String fileName = argv[1];
    UImanager->ApplyCommand(command + fileName);
  }

  delete visManager;
  delete runManager;
  return 0;
}
