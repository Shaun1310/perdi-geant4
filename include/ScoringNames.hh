#ifndef SCORING_NAMES_HH
#define SCORING_NAMES_HH

// Shared identifiers so DetectorConstruction (where the scorer is created)
// and RunAction (where the scorer is read out) always agree on names.
//
// In DetectorConstruction::ConstructSDandField(), the MultiFunctionalDetector
// must be built as:
//   auto* sd = new G4MultiFunctionalDetector(ScoringNames::kSDName);
// with the two primitive scorers registered to it as:
//   sd->RegisterPrimitive(new G4PSDoseDeposit3D(
//       ScoringNames::kDoseScorer, 200, 600, 1, /*depi=*/0, /*depj=*/1, /*depk=*/2));
//   sd->RegisterPrimitive(new G4PSEnergyDeposit3D(
//       ScoringNames::kEdepScorer, 200, 600, 1, /*depi=*/0, /*depj=*/1, /*depk=*/2));
//
// depi/depj/depk assume the touchable hierarchy from the leaf voxel upward is:
//   depth 0 = X replica (leaf voxel, 200 slices)  -> i index, nx = 200
//   depth 1 = Y replica (600 slices)               -> j index, ny = 600
//   depth 2 = static envelope G4PVPlacement, replica# always 0 -> k index, nz = 1
// (This matches the nested G4PVReplica construction in instructions.md §3 —
//  Y-replica outside, X-replica inside, envelope placed once above both.)
// If your hierarchy differs (e.g. no separate envelope volume), adjust depk,
// or query touchable->GetHistoryDepth() at runtime to confirm.

namespace ScoringNames {
  constexpr const char* kSDName         = "WaterPhantomSD";
  constexpr const char* kDoseScorer     = "Dose";
  constexpr const char* kEdepScorer     = "Edep";
  constexpr const char* kDoseCollection = "WaterPhantomSD/Dose";
  constexpr const char* kEdepCollection = "WaterPhantomSD/Edep";
}

#endif
