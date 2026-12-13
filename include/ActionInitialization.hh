//==============================================================================
// ActionInitialization.hh
//
// Registers all G4VUserAction classes for the pERDI simulation. In MT mode,
// Build() runs once per worker thread (every action that touches per-event
// data goes here); BuildForMaster() runs once on the master thread and only
// ever needs a RunAction (for merging results across workers at end-of-run).
// In sequential (non-MT) builds, only Build() is called.
//==============================================================================
#ifndef ACTION_INITIALIZATION_HH
#define ACTION_INITIALIZATION_HH

#include "G4VUserActionInitialization.hh"

class ActionInitialization : public G4VUserActionInitialization
{
  public:
    ActionInitialization();
    ~ActionInitialization() override;

    void BuildForMaster() const override;
    void Build() const override;
};

#endif // ACTION_INITIALIZATION_HH
