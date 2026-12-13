//==============================================================================
// ActionInitialization.cc
//==============================================================================
#include "ActionInitialization.hh"
#include "PrimaryGeneratorAction.hh"
#include "RunAction.hh"

// EventAction / SteppingAction are not needed yet - the primitive scorers
// registered in DetectorConstruction already capture everything the build
// spec asks for (per-voxel dose + energy deposit). Add them only if you
// later need per-event/per-step hooks (e.g. live progress logging).

ActionInitialization::ActionInitialization()
: G4VUserActionInitialization()
{}

ActionInitialization::~ActionInitialization()
{}

void ActionInitialization::BuildForMaster() const
{
  // MT mode only, master thread: no event loop runs here, so only a
  // RunAction belongs in this method - it merges worker-thread Run results
  // at EndOfRunAction and writes the CSV/manifest (instructions.md section 8).
  // Harmless no-op-equivalent in sequential (non-MT) builds.
  SetUserAction(new RunAction());
}

void ActionInitialization::Build() const
{
  // Runs on every worker thread (or the single thread in sequential mode).
  SetUserAction(new PrimaryGeneratorAction());
  SetUserAction(new RunAction());
}
