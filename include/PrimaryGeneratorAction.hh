//==============================================================================
// PrimaryGeneratorAction.hh
//
// pERDI proton-radiography simulation - primary generator.
// Reference: Alaka B.G. et al., "A comparative study of machine-learning
// approaches in proton radiography using energy-resolved dose function",
// Physica Medica 106 (2023) 102525.  Build spec section 4 ("Beam / Primary
// Generator") and section 6 ("Z-axis Layout").
//
// Behaviour:
//   - One proton fired per event (via G4ParticleGun).
//   - Position resampled every event, uniform over a 300 mm (Y) x 100 mm (X)
//     plane at Z = fZSource, matching the detector's transverse footprint.
//   - Direction fixed at (0,0,1) for every primary - the paper describes no
//     angular divergence anywhere.
//   - Energy is taken from ONE entry of the 47-value paper table
//     (100-219 MeV, i = 0..46) per Geant4 Run. This class does NOT cycle
//     energies internally - select the energy for the next run via the
//     macro command below, then call /run/beamOn.
//   - Primaries-per-energy (1e4 for testing, up to 1e7 for the full paper
//     run) is intentionally NOT a member here - it is just the N passed to
//     "/run/beamOn N" in your macro, per spec section 4/8.
//
// Macro-callable UI command (in addition to the built-in G4ParticleGun
// commands such as /gun/energy, /gun/particle, ...):
//   /pERDI/gun/energyIndex <0..46>   - select an exact table energy by index
//==============================================================================
#ifndef PRIMARY_GENERATOR_ACTION_HH
#define PRIMARY_GENERATOR_ACTION_HH

#include "G4VUserPrimaryGeneratorAction.hh"
#include "globals.hh"

#include <array>

class G4ParticleGun;
class G4Event;
class G4GenericMessenger;

class PrimaryGeneratorAction : public G4VUserPrimaryGeneratorAction
{
  public:
    PrimaryGeneratorAction();
    ~PrimaryGeneratorAction() override;

    // Required G4 interface - called once per event by the run manager.
    void GeneratePrimaries(G4Event* anEvent) override;

    //------------------------------------------------------------------
    // 47-value paper energy table (build spec section 4):
    //   E_i = 100 + i * 2.586956522 MeV,  i = 0..46
    // Values are returned already in Geant4 internal energy units.
    //------------------------------------------------------------------
    static constexpr G4int kNumEnergies = 47;
    static const std::array<G4double, kNumEnergies>& GetEnergyTable();

    // Select the current run's beam energy by index into the table above.
    // Safer than typing exact MeV values by hand via /gun/energy.
    void SetEnergyIndex(G4int idx);
    G4int GetCurrentEnergyIndex() const { return fEnergyIndex; }
    G4double GetCurrentEnergy() const; // MeV-valued G4double; for RunAction
                                        // file naming (dose_<CONFIG>_E<..>.csv)

    // Sampling-plane geometry (build spec sections 4 & 6). Defaults match
    // the spec exactly; setters exist so the layout can be tuned from a
    // macro without recompiling, e.g. once real Fig. 1 numbers are known.
    void SetSourceZ(G4double z)             { fZSource = z; }
    void SetPlaneHalfWidthX(G4double halfX) { fHalfSizeX = halfX; }
    void SetPlaneHalfWidthY(G4double halfY) { fHalfSizeY = halfY; }
    G4double GetSourceZ() const             { return fZSource; }

    const G4ParticleGun* GetParticleGun() const { return fParticleGun; }

  private:
    static std::array<G4double, kNumEnergies> BuildEnergyTable();
    void DefineCommands();

    G4ParticleGun*      fParticleGun = nullptr;
    G4GenericMessenger* fMessenger   = nullptr;

    // Sampling plane, spec sections 4/6: 300 mm (Y) x 100 mm (X) at
    // Z = -350 mm. Values are stored already in Geant4 internal (mm) units.
    G4double fZSource   = -350.0; // mm
    G4double fHalfSizeX =   50.0; // mm -> full width  100 mm (X)
    G4double fHalfSizeY =  150.0; // mm -> full height 300 mm (Y)

    G4int fEnergyIndex = 0; // index into the energy table; 0 -> 100 MeV
};

#endif // PRIMARY_GENERATOR_ACTION_HH

// Added for MT master thread access
