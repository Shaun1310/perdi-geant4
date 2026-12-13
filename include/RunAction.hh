#ifndef RUN_ACTION_HH
#define RUN_ACTION_HH

#include "G4UserRunAction.hh"
#include "globals.hh"
#include <vector>

class G4Run;

// One G4Run == one (geometry config, energy) point, per instructions.md §8.
// GenerateRun() hands back a custom Run that accumulates the dose/edep
// scorers; EndOfRunAction() (on the master thread only) flattens the merged
// hits map into a 600x200 CSV and appends a record to that config's
// manifest.json.
class RunAction : public G4UserRunAction
{
  public:
    RunAction();
    ~RunAction() override = default;

    G4Run* GenerateRun() override;
    void BeginOfRunAction(const G4Run* run) override;
    void EndOfRunAction(const G4Run* run) override;

  private:
    void WriteDoseCSV(const G4Run* run) const;
    void WriteManifest() const;
    G4String CurrentConfigName() const;
    G4double CurrentEnergyMeV() const;

    G4int fDoseCollectionID = -1;
    G4int fEdepCollectionID = -1;

    // Accumulated across every EndOfRunAction call within this config's
    // run set; manifest.json is rewritten (not appended-to) each time, so
    // it's always valid even if the batch is interrupted partway through.
    struct RunRecord {
      G4double energyMeV;
      G4long   nPrimaries;
      long     rngSeed;
    };
    std::vector<RunRecord> fRunLog;
};

#endif
