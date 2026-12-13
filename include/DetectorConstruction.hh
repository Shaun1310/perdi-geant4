//==============================================================================
// DetectorConstruction.hh
//
// pERDI proton-radiography simulation - geometry.
// Build spec sections 2 (world), 3 (voxelized water-phantom detector),
// 5 (imaged wedge/staircase objects), 6 (Z-axis layout).
//
// Geometry config is selected by NAME (a G4String), not an enum, because
// it is set through a G4GenericMessenger UI command
// (/pERDI/geometry/config <name>) which needs a directly-streamable type.
// Valid names: S0, S600, S300, S60, S30, S15, S10. Anything unrecognized
// (including "SA", which is not implemented yet - see instructions.md
// section 5.3) falls back to S600 with a warning; replace
// BuildImagedObject()/StepsForConfig() once SA is defined.
//==============================================================================
#ifndef DETECTOR_CONSTRUCTION_HH
#define DETECTOR_CONSTRUCTION_HH

#include "G4VUserDetectorConstruction.hh"
#include "globals.hh"

class G4LogicalVolume;
class G4VPhysicalVolume;
class G4GenericMessenger;

class DetectorConstruction : public G4VUserDetectorConstruction
{
  public:
    DetectorConstruction();
    ~DetectorConstruction() override;

    G4VPhysicalVolume* Construct() override;
    void ConstructSDandField() override;

    // Select imaged-object geometry before /run/initialize (or after, from
    // Idle state - it triggers a geometry reinitialize either way).
    // Callable from a macro as: /pERDI/geometry/config <name>
    void SetConfig(const G4String& configName);

    // Human-readable name, matches instructions.md section 8 file-naming
    // convention (dose_<CONFIG>_E<energy>.csv). RunAction reads this
    // directly for its CSV/manifest output.
    G4String GetConfigName() const { return fConfigName; }

  private:
    static G4int StepsForConfig(const G4String& configName);

    void DefineMaterials();
    G4VPhysicalVolume* DefineVolumes();
    void BuildImagedObject(G4LogicalVolume* worldLV);

    // --- Geometry constants: see instructions.md sections 2, 3, 5, 6 ---
    static const G4double kWorldHalfX;
    static const G4double kWorldHalfY;
    static const G4double kWorldHalfZ;

    static const G4double kDetHalfX;
    static const G4double kDetHalfY;
    static const G4double kDetHalfZ;
    static const G4int    kNVoxelY;
    static const G4int    kNVoxelX;
    static const G4double kDetPosZ;

    static const G4double kObjectHalfX;
    static const G4double kObjectSpanY;
    static const G4double kObjectFrontZ;
    static const G4int    kSmoothWedgeSteps;

    G4String fConfigName    = "S0";
    G4bool   fCheckOverlaps = true;

    // Leaf voxel logical volume (0.5 x 0.5 x 1 mm) - the sensitive detector
    // attaches here in ConstructSDandField(). Set once in DefineVolumes();
    // the pointer stays valid for every worker thread's SD setup afterwards.
    G4LogicalVolume* fVoxelLV = nullptr;

    G4GenericMessenger* fMessenger = nullptr;
};

#endif // DETECTOR_CONSTRUCTION_HH
