#include <cstdlib>
#include "RunAction.hh"
#include "Run.hh"
#include "ScoringNames.hh"

#include "DetectorConstruction.hh"
#include "PrimaryGeneratorAction.hh"

#include "G4Run.hh"
#include "G4RunManager.hh"
#include "G4SDManager.hh"
#include "G4THitsMap.hh"
#include "Randomize.hh"

#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace {
  // Must match the voxel grid in instructions.md §3.
  constexpr G4int kNx = 200; // X columns
  constexpr G4int kNy = 600; // Y rows
}

RunAction::RunAction()
  : G4UserRunAction()
{}

G4Run* RunAction::GenerateRun()
{
  // Resolved once (first run) and cached; scorer registration doesn't
  // change between runs.
  if (fDoseCollectionID < 0) {
    fDoseCollectionID =
      G4SDManager::GetSDMpointer()->GetCollectionID(ScoringNames::kDoseCollection);
  }
  if (fEdepCollectionID < 0) {
    fEdepCollectionID =
      G4SDManager::GetSDMpointer()->GetCollectionID(ScoringNames::kEdepCollection);
  }
  return new Run(fDoseCollectionID, fEdepCollectionID);
}

void RunAction::BeginOfRunAction(const G4Run* /*run*/)
{
  G4cout << "RunAction: starting run  config=" << CurrentConfigName()
         << "  E=" << CurrentEnergyMeV() << " MeV" << G4endl;
}

void RunAction::EndOfRunAction(const G4Run* run)
{
  if (run->GetNumberOfEvent() == 0) return;
  if (!IsMaster()) return; // in MT builds, only the merged master-thread Run writes output

  WriteDoseCSV(run);

  fRunLog.push_back({ CurrentEnergyMeV(),
                       static_cast<G4long>(run->GetNumberOfEvent()),
                       static_cast<long>(G4Random::getTheSeed()) });
  WriteManifest();
}

G4String RunAction::CurrentConfigName() const
{
  const auto* det = static_cast<const DetectorConstruction*>(
      G4RunManager::GetRunManager()->GetUserDetectorConstruction());
  return det ? det->GetConfigName() : G4String("UNKNOWN");
}

G4double RunAction::CurrentEnergyMeV() const{
  // Bypass MT thread sync by reading the energy directly from Bash
  const char* env_e = std::getenv("PERDI_ENERGY_MEV");
  if (env_e) return std::atof(env_e);
  return -1.0;
}

void RunAction::WriteDoseCSV(const G4Run* run) const
{
  const auto* localRun = static_cast<const Run*>(run);
  const G4String config  = CurrentConfigName();
  const G4double energy  = CurrentEnergyMeV();

  std::ostringstream dirStream;
  dirStream << "output/" << config;
  std::system(("mkdir -p " + dirStream.str()).c_str());

  auto writeMatrix = [&](const G4THitsMap<G4double>& map, const G4String& quantity) {
    std::ostringstream fname;
    fname << dirStream.str() << "/" << quantity << "_" << config
          << "_E" << std::fixed << std::setprecision(3) << energy << ".csv";

    std::ofstream out(fname.str());
    if (!out) {
      G4cerr << "RunAction: could not open " << fname.str() << " for writing" << G4endl;
      return;
    }

    const auto* mapPtr = map.GetMap();
    for (G4int j = 0; j < kNy; ++j) {
      for (G4int i = 0; i < kNx; ++i) {
        const G4int idx = i * kNy + j;
        G4double value = 0.0;
        auto it = mapPtr->find(idx);
        if (it != mapPtr->end() && it->second) value = *(it->second);
        out << value;
        if (i + 1 < kNx) out << ",";
      }
      out << "\n";
    }
  };

  writeMatrix(localRun->GetDoseMap(), "dose");
  writeMatrix(localRun->GetEdepMap(), "edep");

  G4cout << "RunAction: wrote " << dirStream.str() << "/dose_" << config
         << "_E" << std::fixed << std::setprecision(3) << energy << ".csv" << G4endl;
}

void RunAction::WriteManifest() const
{
  const G4String config = CurrentConfigName();
  std::ostringstream path;
  path << "output/" << config << "/manifest.json";

  std::ofstream out(path.str());
  if (!out) {
    G4cerr << "RunAction: could not open manifest at " << path.str() << G4endl;
    return;
  }

  out << "{\n";
  out << "  \"config\": \"" << config << "\",\n";
  out << "  \"gridRows\": " << kNy << ",\n";
  out << "  \"gridCols\": " << kNx << ",\n";
  out << "  \"physicsList\": \"QGSP_BIC_HP + G4EmStandardPhysics_option4\",\n";
  out << "  \"runs\": [\n";
  for (size_t k = 0; k < fRunLog.size(); ++k) {
    const auto& r = fRunLog[k];
    out << "    { \"energyMeV\": " << std::fixed << std::setprecision(3) << r.energyMeV
        << ", \"primaries\": " << r.nPrimaries
        << ", \"rngSeed\": " << r.rngSeed << " }";
    if (k + 1 < fRunLog.size()) out << ",";
    out << "\n";
  }
  out << "  ]\n";
  out << "}\n";
}
