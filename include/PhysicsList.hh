//==============================================================================
// PhysicsList.hh
//
// pERDI proton-radiography simulation - physics list (build spec section 7).
//
// "Full" mode (default) reconstructs QGSP_BIC_HP's own physics-constructor
// composition, but with G4EmStandardPhysics_option4 substituted for the
// default G4EmStandardPhysics. This is done as an explicit list of
// RegisterPhysics() calls rather than by subclassing QGSP_BIC_HP and
// calling ReplacePhysics(new G4EmStandardPhysics_option4()):
// ReplacePhysics() only swaps a constructor that shares the same internal
// physics-constructor name, and option4 does not share QGSP_BIC_HP's
// default EM constructor's name - so that call would silently ADD option4
// alongside the default EM physics instead of replacing it. Rebuilding the
// list explicitly avoids that failure mode entirely.
//
// "Lean" mode (opt-in) drops all hadronic-interaction constructors and
// keeps only EM + decay - build spec section 7's alternative, flagged
// there as "not yet decided", so it is exposed here as a constructor
// argument rather than picked for you.
//==============================================================================
#ifndef PHYSICS_LIST_HH
#define PHYSICS_LIST_HH

#include "G4VModularPhysicsList.hh"
#include "globals.hh"

class PhysicsList : public G4VModularPhysicsList
{
  public:
    // useHadronics = true  -> QGSP_BIC_HP-equivalent + G4EmStandardPhysics_option4
    // useHadronics = false -> G4EmStandardPhysics_option4 + G4DecayPhysics only
    explicit PhysicsList(G4bool useHadronics = true, G4int verbose = 1);
    ~PhysicsList() override = default;

    void SetCuts() override;

  private:
    void RegisterFullPhysics(G4int verbose);
    void RegisterLeanPhysics(G4int verbose);
};

#endif // PHYSICS_LIST_HH
