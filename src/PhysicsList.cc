//==============================================================================
// PhysicsList.cc
//==============================================================================
#include "PhysicsList.hh"

#include "G4SystemOfUnits.hh"

// EM / MSC - the paper's central physics (range-mixing / MCS blur).
#include "G4EmStandardPhysics_option4.hh"

// Everything else needed to reproduce QGSP_BIC_HP's own composition.
#include "G4DecayPhysics.hh"
#include "G4EmExtraPhysics.hh"
#include "G4HadronElasticPhysicsHP.hh"
#include "G4HadronPhysicsQGSP_BIC_HP.hh"
#include "G4IonPhysics.hh"
#include "G4NeutronTrackingCut.hh"
#include "G4RadioactiveDecayPhysics.hh"
#include "G4StoppingPhysics.hh"

PhysicsList::PhysicsList(G4bool useHadronics, G4int verbose)
: G4VModularPhysicsList()
{
  SetVerboseLevel(verbose);

  // Matches QGSP_BIC_HP's own default production-cut threshold. Worth
  // revisiting given the 0.5 mm voxel pitch (spec section 3) - a 0.7 mm
  // cut means some secondaries deposit dose outside their production
  // voxel by default; left untouched here since the spec doesn't call
  // for a specific value.
  defaultCutValue = 0.7 * mm;

  if (useHadronics) {
    RegisterFullPhysics(verbose);
  } else {
    RegisterLeanPhysics(verbose);
  }
}

void PhysicsList::RegisterFullPhysics(G4int verbose)
{
  // EM + MSC: G4EmStandardPhysics_option4 in place of the default
  // G4EmStandardPhysics - the high-accuracy Urban MSC configuration.
  RegisterPhysics(new G4EmStandardPhysics_option4(verbose));

  // Below: QGSP_BIC_HP's composition, reproduced as-is.
  RegisterPhysics(new G4EmExtraPhysics(verbose));            // synchrotron/GN etc.
  RegisterPhysics(new G4DecayPhysics(verbose));
  RegisterPhysics(new G4RadioactiveDecayPhysics(verbose));
  RegisterPhysics(new G4HadronElasticPhysicsHP(verbose));
  RegisterPhysics(new G4HadronPhysicsQGSP_BIC_HP(verbose));  // QGSP+BIC, HP inelastic
  RegisterPhysics(new G4StoppingPhysics(verbose));
  RegisterPhysics(new G4IonPhysics(verbose));
  RegisterPhysics(new G4NeutronTrackingCut(verbose));
}

void PhysicsList::RegisterLeanPhysics(G4int verbose)
{
  // Build spec section 7, "leaner alternative": EM + decay only, no
  // hadronic interaction models. Elastic/inelastic proton-nucleus
  // interactions "barely matter" at 100-220 MeV per the spec, so this
  // trades that small nuclear-interaction fidelity for a large speedup.
  RegisterPhysics(new G4EmStandardPhysics_option4(verbose));
  RegisterPhysics(new G4DecayPhysics(verbose));
}

void PhysicsList::SetCuts()
{
  SetCutsWithDefault();
}
