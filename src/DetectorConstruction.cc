#include "DetectorConstruction.hh"

#include "G4Box.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4PVReplica.hh"
#include "G4NistManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4VisAttributes.hh"
#include "G4Colour.hh"

#include "G4MultiFunctionalDetector.hh"
#include "G4PSDoseDeposit3D.hh"
#include "G4PSEnergyDeposit3D.hh"
#include "G4SDManager.hh"

#include "G4GenericMessenger.hh"
#include "G4RunManager.hh"

#include "ScoringNames.hh"

// ---------------------------------------------------------------------
// Geometry constants - see geant4_simulation_spec.md sections 2, 3, 5, 6
// ---------------------------------------------------------------------
const G4double DetectorConstruction::kWorldHalfX = 300.0 * mm;
const G4double DetectorConstruction::kWorldHalfY = 300.0 * mm;
const G4double DetectorConstruction::kWorldHalfZ = 500.0 * mm;

const G4double DetectorConstruction::kDetHalfX = 50.0 * mm;
const G4double DetectorConstruction::kDetHalfY = 150.0 * mm;
const G4double DetectorConstruction::kDetHalfZ = 0.5 * mm;
const G4int    DetectorConstruction::kNVoxelY  = 600;
const G4int    DetectorConstruction::kNVoxelX  = 200;
const G4double DetectorConstruction::kDetPosZ  = 50.0 * mm;

const G4double DetectorConstruction::kObjectHalfX  = 50.0 * mm;
const G4double DetectorConstruction::kObjectSpanY  = 300.0 * mm;
const G4double DetectorConstruction::kObjectFrontZ = -300.0 * mm;
const G4int    DetectorConstruction::kSmoothWedgeSteps = 3000;

DetectorConstruction::DetectorConstruction()
{
  fMessenger = new G4GenericMessenger(this, "/pERDI/geometry/",
                                       "Imaged-object geometry control");
  fMessenger->DeclareMethod("config", &DetectorConstruction::SetConfig)
    .SetGuidance("Select imaged-object config: S0, S600, S300, S60, S30, S15, S10")
    .SetStates(G4State_PreInit, G4State_Idle);
}

DetectorConstruction::~DetectorConstruction()
{
  delete fMessenger;
}

void DetectorConstruction::SetConfig(const G4String& configName)
{
  fConfigName = configName;
  // Structural change (different number of volumes) - needs a full
  // geometry rebuild, not just a parameter update. If your Geant4 version
  // rejects this call, check G4RunManager.hh for the equivalent in your
  // version; the fallback is calling Construct() manually and passing the
  // result to G4RunManager::GetRunManager()->DefineWorldVolume(..., true).
  if (G4RunManager::GetRunManager()) {
    G4RunManager::GetRunManager()->ReinitializeGeometry(true);
  }
}

G4int DetectorConstruction::StepsForConfig(const G4String& configName)
{
  if (configName == "S0")   return kSmoothWedgeSteps;
  if (configName == "S600") return 600;
  if (configName == "S300") return 300;
  if (configName == "S60")  return 60;
  if (configName == "S30")  return 30;
  if (configName == "S15")  return 15;
  if (configName == "S10")  return 10;

  G4cerr << "DetectorConstruction: unrecognized config '" << configName
         << "' (SA is not implemented yet - see spec.md section 5.3). "
         << "Falling back to S600 (600 steps)." << G4endl;
  return 600;
}

void DetectorConstruction::DefineMaterials()
{
  auto* nist = G4NistManager::Instance();
  nist->FindOrBuildMaterial("G4_AIR");
  nist->FindOrBuildMaterial("G4_WATER");
}

G4VPhysicalVolume* DetectorConstruction::Construct()
{
  DefineMaterials();
  return DefineVolumes();
}

G4VPhysicalVolume* DetectorConstruction::DefineVolumes()
{
  auto* nist = G4NistManager::Instance();
  G4Material* airMat   = nist->FindOrBuildMaterial("G4_AIR");
  G4Material* waterMat = nist->FindOrBuildMaterial("G4_WATER");

  // --- World ---
  auto* worldS  = new G4Box("World", kWorldHalfX, kWorldHalfY, kWorldHalfZ);
  auto* worldLV = new G4LogicalVolume(worldS, airMat, "World");
  worldLV->SetVisAttributes(G4VisAttributes::GetInvisible());
  auto* worldPV = new G4PVPlacement(nullptr, G4ThreeVector(), worldLV,
                                     "World", nullptr, false, 0, fCheckOverlaps);

  // --- Imaged object (wedge / staircase) ---
  BuildImagedObject(worldLV);

  // --- Detector: 300(Y) x 100(X) x 1(Z) mm water box ---
  auto* detS  = new G4Box("Detector", kDetHalfX, kDetHalfY, kDetHalfZ);
  auto* detLV = new G4LogicalVolume(detS, waterMat, "DetectorLV");
  new G4PVPlacement(nullptr, G4ThreeVector(0, 0, kDetPosZ), detLV,
                     "Detector", worldLV, false, 0, fCheckOverlaps);

  auto* detVis = new G4VisAttributes(G4Colour(0.3, 0.3, 0.8, 0.4));
  detVis->SetForceWireframe(true);
  detLV->SetVisAttributes(detVis);

  // --- Voxelization: nested replicas, Y first (600), then X (200) ---
  // Row: full width in X, one voxel-row thick in Y, full detector depth in Z
  const G4double rowHalfY = kDetHalfY / kNVoxelY;
  auto* rowS  = new G4Box("Row", kDetHalfX, rowHalfY, kDetHalfZ);
  auto* rowLV = new G4LogicalVolume(rowS, waterMat, "RowLV");
  new G4PVReplica("Row", rowLV, detLV, kYAxis, kNVoxelY, 2.0 * rowHalfY);

  // Voxel: one pixel, 0.5 x 0.5 x 1 mm
  const G4double voxHalfX = kDetHalfX / kNVoxelX;
  auto* voxS  = new G4Box("Voxel", voxHalfX, rowHalfY, kDetHalfZ);
  auto* voxLV = new G4LogicalVolume(voxS, waterMat, "VoxelLV");
  new G4PVReplica("Voxel", voxLV, rowLV, kXAxis, kNVoxelX, 2.0 * voxHalfX);

  fVoxelLV = voxLV;  // stored for ConstructSDandField()

  return worldPV;
}

void DetectorConstruction::BuildImagedObject(G4LogicalVolume* worldLV)
{
  auto* nist = G4NistManager::Instance();
  G4Material* waterMat = nist->FindOrBuildMaterial("G4_WATER");

  const G4int    N  = StepsForConfig(fConfigName);
  const G4double dY = kObjectSpanY / N;  // step width in Y = step thickness increment

  auto* stepVis = new G4VisAttributes(G4Colour(0.2, 0.6, 0.9, 0.6));

  for (G4int k = 0; k < N; ++k) {
    const G4double thickness = (k + 1) * dY;          // 0 < thickness <= 300 mm
    const G4double yCenter   = -kObjectSpanY / 2.0 + (k + 0.5) * dY;
    const G4double zCenter   = -thickness / 2.0;

    auto* stepS = new G4Box("ObjectStep", kObjectHalfX, dY / 2.0, thickness / 2.0);
    auto* stepLV = new G4LogicalVolume(stepS, waterMat, "ObjectStepLV");
    stepLV->SetVisAttributes(stepVis);

    new G4PVPlacement(nullptr, G4ThreeVector(0, yCenter, zCenter), stepLV,
                       "ObjectStep", worldLV, false, k, fCheckOverlaps);
  }
}

void DetectorConstruction::ConstructSDandField()
{
  // Sensitive detectors must be (re)built per worker thread in MT mode -
  // this method is called once per thread by the kernel, using the shared
  // logical-volume pointer stored during DefineVolumes().
  auto* sd = new G4MultiFunctionalDetector(ScoringNames::kSDName);
  G4SDManager::GetSDMpointer()->AddNewDetector(sd);

  // Depth convention for OUR nested-replica hierarchy: the scored leaf
  // volume (Voxel, replicated along X, 200 bins) is depth 0, its mother
  // (Row, replicated along Y, 600 bins) is depth 1, and the non-replicated
  // Detector placement above that is depth 2 (always index 0). Each
  // (ni,nj,nk) bin count is paired with the (depi,depj,depk) that actually
  // produces that many distinct replica numbers - the G4PSxxx3D default
  // depths (2,1,0) assume a different nesting order than ours and would
  // misindex here, so they're passed explicitly on both scorers.
  sd->RegisterPrimitive(new G4PSDoseDeposit3D(
      ScoringNames::kDoseScorer, kNVoxelX, kNVoxelY, 1, /*depi=*/0, /*depj=*/1, /*depk=*/2));
  sd->RegisterPrimitive(new G4PSEnergyDeposit3D(
      ScoringNames::kEdepScorer, kNVoxelX, kNVoxelY, 1, /*depi=*/0, /*depj=*/1, /*depk=*/2));

  SetSensitiveDetector(fVoxelLV, sd);
}
