//==============================================================================
// PrimaryGeneratorAction.cc
//==============================================================================
#include "PrimaryGeneratorAction.hh"



#include "G4Event.hh"
#include "G4GenericMessenger.hh"
#include "G4ParticleDefinition.hh"
#include "G4ParticleGun.hh"
#include "G4ParticleTable.hh"
#include "G4SystemOfUnits.hh"
#include "G4ThreeVector.hh"
#include "Randomize.hh"

PrimaryGeneratorAction::PrimaryGeneratorAction()
: G4VUserPrimaryGeneratorAction()
{
  // One primary proton per event. The 1e4-1e7 "primaries/energy" knob from
  // the build spec is NOT handled here - it is whatever N is passed to
  // /run/beamOn N in the macro, deliberately kept out of source code.
  fParticleGun = new G4ParticleGun(1);

  G4ParticleDefinition* proton =
    G4ParticleTable::GetParticleTable()->FindParticle("proton");
  fParticleGun->SetParticleDefinition(proton);

  // No angular spread anywhere in the paper: every primary travels along +Z.
  fParticleGun->SetParticleMomentumDirection(G4ThreeVector(0., 0., 1.));

  // Default to the first table entry (100 MeV). Position set here is a
  // placeholder only - GeneratePrimaries() overwrites it every event.
  fParticleGun->SetParticleEnergy(GetEnergyTable()[fEnergyIndex]);
  fParticleGun->SetParticlePosition(G4ThreeVector(0., 0., fZSource));

  DefineCommands();
}

PrimaryGeneratorAction::~PrimaryGeneratorAction()
{
  delete fMessenger;
  delete fParticleGun;
}

void PrimaryGeneratorAction::GeneratePrimaries(G4Event* anEvent)
{
  // Uniform smear over the 300 mm (Y) x 100 mm (X) sampling plane,
  // co-planar with (i.e. matching the transverse footprint of) the
  // detector face - build spec section 4.
  const G4double x = fHalfSizeX * (2.0 * G4UniformRand() - 1.0); // [-50, +50] mm
  const G4double y = fHalfSizeY * (2.0 * G4UniformRand() - 1.0); // [-150, +150] mm
  const G4double z = fZSource;                                   // fixed plane

  fParticleGun->SetParticlePosition(G4ThreeVector(x, y, z));
  fParticleGun->GeneratePrimaryVertex(anEvent);
}

std::array<G4double, PrimaryGeneratorAction::kNumEnergies>
PrimaryGeneratorAction::BuildEnergyTable()
{
  std::array<G4double, kNumEnergies> table{};

  constexpr G4double eMin = 100.0; // MeV
  constexpr G4double eMax = 219.0; // MeV
  constexpr G4double step = (eMax - eMin) / (kNumEnergies - 1); // 2.586956522 MeV

  for (G4int i = 0; i < kNumEnergies; ++i) {
    table[i] = (eMin + static_cast<G4double>(i) * step) * MeV;
  }
  return table;
}

const std::array<G4double, PrimaryGeneratorAction::kNumEnergies>&
PrimaryGeneratorAction::GetEnergyTable()
{
  static const std::array<G4double, kNumEnergies> table = BuildEnergyTable();
  return table;
}

void PrimaryGeneratorAction::SetEnergyIndex(G4int idx)
{
  if (idx < 0 || idx >= kNumEnergies) {
    G4cerr << "PrimaryGeneratorAction::SetEnergyIndex - index " << idx
           << " out of range [0, " << kNumEnergies - 1 << "]; ignored."
           << G4endl;
    return;
  }
  fEnergyIndex = idx;
  fParticleGun->SetParticleEnergy(GetEnergyTable()[fEnergyIndex]);
}

G4double PrimaryGeneratorAction::GetCurrentEnergy() const
{
  return fParticleGun->GetParticleEnergy();
}

void PrimaryGeneratorAction::DefineCommands()
{
  fMessenger = new G4GenericMessenger(this, "/pERDI/gun/",
    "Primary generator controls for the pERDI proton beam.");

  auto& energyIdxCmd = fMessenger->DeclareMethod(
    "energyIndex", &PrimaryGeneratorAction::SetEnergyIndex,
    "Select the beam energy by index (0-46) into the paper's 47-value "
    "100-219 MeV table. Guarantees an exact table value, unlike typing "
    "MeV numbers into /gun/energy by hand.");
  energyIdxCmd.SetParameterName("index", false);
  energyIdxCmd.SetRange("index>=0 && index<47");
}
