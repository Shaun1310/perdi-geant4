#include "Run.hh"

#include "G4Event.hh"
#include "G4HCofThisEvent.hh"

Run::Run(G4int doseCollectionID, G4int edepCollectionID)
  : G4Run(),
    fDoseCollectionID(doseCollectionID),
    fEdepCollectionID(edepCollectionID)
{}

void Run::RecordEvent(const G4Event* event)
{
  // Base-class bookkeeping (increments the processed-event counter).
  G4Run::RecordEvent(event);

  G4HCofThisEvent* hce = event->GetHCofThisEvent();
  if (!hce) return;

  if (fDoseCollectionID >= 0) {
    auto* evtDose = static_cast<G4THitsMap<G4double>*>(hce->GetHC(fDoseCollectionID));
    if (evtDose) fDoseMap += *evtDose;
  }

  if (fEdepCollectionID >= 0) {
    auto* evtEdep = static_cast<G4THitsMap<G4double>*>(hce->GetHC(fEdepCollectionID));
    if (evtEdep) fEdepMap += *evtEdep;
  }
}

void Run::Merge(const G4Run* run)
{
  const auto* localRun = static_cast<const Run*>(run);
  fDoseMap += localRun->fDoseMap;
  fEdepMap += localRun->fEdepMap;
  G4Run::Merge(run);
}
