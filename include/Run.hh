#ifndef RUN_HH
#define RUN_HH

#include "G4Run.hh"
#include "G4THitsMap.hh"

// Custom Run class: accumulates the dose (and raw energy-deposit) scorer
// output across every event in a run, and merges correctly across worker
// threads in multithreaded builds (RunAction::EndOfRunAction only sees the
// fully-merged version, on the master thread).
class Run : public G4Run
{
  public:
    Run(G4int doseCollectionID, G4int edepCollectionID);
    ~Run() override = default;

    void RecordEvent(const G4Event* event) override;
    void Merge(const G4Run* run) override;

    const G4THitsMap<G4double>& GetDoseMap() const { return fDoseMap; }
    const G4THitsMap<G4double>& GetEdepMap() const { return fEdepMap; }

  private:
    G4int fDoseCollectionID;
    G4int fEdepCollectionID;
    G4THitsMap<G4double> fDoseMap;
    G4THitsMap<G4double> fEdepMap;
};

#endif
