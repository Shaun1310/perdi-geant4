# pERDI Geant4 Simulation — Build Specification

Reference: Alaka B.G. et al., *"A comparative study of machine-learning approaches in
proton radiography using energy-resolved dose function"*, Physica Medica 106 (2023) 102525.

This document records the geometry, beam, physics and output parameters of the simulation,
and matches the code used for the final runs. Items pulled directly from the paper are marked
**[PAPER]**. Items derived by cross-checking numbers in the paper are marked **[DERIVED]**
with the reasoning shown. Items with no basis in the paper are marked **[ASSUMPTION]**.

---

## 1. Coordinate System

```
Z : beam axis, protons travel in +Z
Y : "vertical" / H-direction, range spans the object's WEPL gradient (600 px @ 0.5 mm)
X : "horizontal" / W-direction, range spans the object's width (200 px @ 0.5 mm)
Origin: centered on the detector's transverse (X,Y) midpoint, Z=0 at world center
```

All positions below are given as (X, Y, Z) in mm, X and Y centered at 0.

---

## 2. World Volume

| Parameter | Value | Status |
|---|---|---|
| Shape | G4Box | — |
| Half-lengths | 300 × 300 × 500 mm (full 600×600×1000 mm) | **[ASSUMPTION]** generous margin, not physically meaningful |
| Material | G4_AIR (NIST) | **[ASSUMPTION]** paper doesn't state; air is the physically correct default for open-air beamline gaps |

---

## 3. Detector (voxelized water phantom / dose scorer)

**[PAPER]**: *"a water box of dimension 30 cm×10 cm×0.1 cm (H×W×D), split into 600 × 200 × 1
voxels, is used as a proxy for a detector with 600 × 200 pixels."*

| Parameter | Value |
|---|---|
| Material | G4_WATER (NIST) |
| Overall size (H×W×D) | 300 mm (Y) × 100 mm (X) × 1 mm (Z) |
| Voxel grid | 600 (Y) × 200 (X) × 1 (Z) |
| Voxel pitch | 0.5 mm × 0.5 mm × 1 mm |
| Placement | centered at (X=0, Y=0, Z = **Z_det**) |
| **Z_det** | 50 mm **[ASSUMPTION]** — see §6 layout |

**Construction approach**: nested `G4PVReplica` — outer replica slices the 300 mm Y-extent
into 600 slices (kYAxis), inner replica slices the resulting 0.5×100×1 mm slab into 200
slices along X (kXAxis). Final leaf logical volume is a single 0.5×0.5×1 mm voxel — attach
a `G4MultiFunctionalDetector` with a `G4PSDoseDeposit3D` (or `G4PSEnergyDeposit3D`, see §7)
primitive scorer to that leaf volume.

**Scorer index**: Geant4 numbers the scored voxels as `i * 600 + j` (column `i`, row `j`).
The output routine must use the same order.

**Pixel indexing convention**:
- Column index `i` (X, 0–199): `X_i = -50 + (i + 0.5) * 0.5` mm
- Row index `j` (Y, 0–599): `Y_j = -150 + (j + 0.5) * 0.5` mm

---

## 4. Beam / Primary Generator

**[PAPER]**: *"A set of 47 beam energies ranging from 100 MeV to 219 MeV in steps of
approximately 3 MeV... Protons are shot towards the detector volume with the initial
positions smeared uniformly in an area of 300 × 100 mm², co-planar with the detector."*

| Parameter | Value | Status |
|---|---|---|
| Particle | proton | [PAPER] |
| Number of energies | 47 | [PAPER] |
| Energy range | 100.000 – 219.000 MeV | [PAPER] |
| Energy step | (219−100)/46 = **2.58696 MeV** | [DERIVED] — paper says "~3 MeV", exact spacing not given; evenly-spaced assumed |
| Sampling plane size | 300 mm (Y) × 100 mm (X) | [PAPER] — matches detector face exactly |
| Sampling plane Z | **Z_src = −350 mm** | [ASSUMPTION] |
| Position distribution | uniform random in the 300×100 mm² plane | [PAPER] |
| Direction | (0, 0, 1) for all primaries, no angular spread | [DERIVED] — no divergence mentioned anywhere |
| Primaries/energy (testing) | 1×10⁴ – 1×10⁵ | agreed |
| Primaries/energy (final runs) | 1×10⁶ | limited by computing time |
| Primaries/energy (paper, full) | 1×10⁷ (also 5×10⁷ variant) | [PAPER] — expose as a runtime parameter, don't hardcode |

**Full 47-energy list (MeV), E_i = 100 + i × 2.586956522:**

| i | E (MeV) | i | E (MeV) | i | E (MeV) | i | E (MeV) |
|---|---|---|---|---|---|---|---|
|0|100.000|12|131.043|24|162.087|36|193.130|
|1|102.587|13|133.630|25|164.674|37|195.717|
|2|105.174|14|136.217|26|167.261|38|198.304|
|3|107.761|15|138.804|27|169.848|39|200.891|
|4|110.348|16|141.391|28|172.435|40|203.478|
|5|112.935|17|143.978|29|175.022|41|206.065|
|6|115.522|18|146.565|30|177.609|42|208.652|
|7|118.109|19|149.152|31|180.196|43|211.239|
|8|120.696|20|151.739|32|182.783|44|213.826|
|9|123.283|21|154.326|33|185.370|45|216.413|
|10|125.870|22|156.913|34|187.957|46|219.000|
|11|128.457|23|159.500|35|190.543| | |

---

## 5. Imaged Objects (wedge / staircase geometries)

**[PAPER]** Table 1 gives step count and step height per configuration but no absolute wedge
dimensions. **[DERIVED]** cross-check: the calibration WEPL range is 0.5–300 mm in 0.5 mm
steps = exactly 600 distinct values = exactly the 600 pixels over the 300 mm Y-extent.
That forces the smooth wedge (S0) to be a **45° right-triangular prism**: thickness grows
1 mm in Z for every 1 mm in Y, from 0 at the tip to 300 mm at the base. Table 1's "step
height" column equals `300 mm / N_steps` for every single configuration under this model
(600→0.5, 300→1, 60→5, 30→10, 15→20, 10→30 — all match exactly), which is strong
confirmation, not a loose fit. It's also physically sane: the proton range in water at
219 MeV is ≈305 mm, i.e. just enough to punch through the 300 mm-thick end — exactly why
that's the top of the energy set.

**Material for all objects: G4_WATER** [ASSUMPTION, but strongly implied — using water
means physical thickness = WEPL directly, no stopping-power conversion needed, consistent
with how the calibration WEPL library is described].

### 5.1 S0 — calibration wedge
The smooth 45° wedge is approximated by a staircase of **3000 steps of 0.1 mm**, built like
the objects in §5.2. It is 100 mm wide in X and 300 mm long in Y, with thickness growing
from the thin end (Y = −150) to 300 mm at the thick end (Y = +150). The back face is flat,
at Z = 0 (see §6).

Each 0.5 mm detector row covers five steps. The row is labelled with the thickness of the
step containing its centre, `0.5 j + 0.3` mm, so the calibration library runs from
0.30 to 299.80 mm.

### 5.2 Staircase configurations S600 / S300 / S60 / S30 / S15 / S10
Each is a stack of `N` boxes ("steps"), approximating the same 45° ramp:

| Config | N steps | ΔY = Δthickness (mm) | Reference |
|---|---|---|---|
| S600 | 600 | 0.5 | Fig. 3(a) |
| S300 | 300 | 1 | Fig. 3(b) |
| S60  | 60  | 5 | Fig. 3(c) |
| S30  | 30  | 10 | Fig. 3(d) |
| S15  | 15  | 20 | Fig. 3(e) |
| S10  | 10  | 30 | Fig. 3(f) |

For step `k` (k = 0 … N−1):
- Y-extent: `[-150 + k·ΔY, -150 + (k+1)·ΔY]`
- Thickness (Z-extent from the shared back face): `(k+1) · ΔY`
- Each step = one `G4Box`, half-lengths `(50, ΔY/2, (k+1)·ΔY/2)` mm, X full width
- All steps share the same back face at Z = 0, so place each box's center at
  `Z = −(k+1)·ΔY/2`
- Y center: `-150 + (k+0.5)·ΔY`

### 5.3 SA — arbitrary shape
**Not attempted.** The paper does not define it (only "Fig. 3(g), arbitrary shape"). The code
treats `SA`, or any unknown name, as S600 and prints a warning.

---

## 6. Z-axis Layout (beam → wedge → detector)

**[ASSUMPTION]** — the standoff distances in the paper's Fig. 1 could not be read reliably.
All objects share the same back face, so every detector pixel is the same distance behind
the object.

| Element | Z position |
|---|---|
| Beam sampling plane | −350 mm |
| Front face of the thickest step | −300 mm |
| Back face of all objects | 0 mm |
| Detector front face | +49.5 mm |
| Detector centre | +50 mm |
| Detector back face | +50.5 mm |

---

## 7. Physics List

A modular list with the composition of `QGSP_BIC_HP`, with the default EM constructor
replaced.

| Component | Constructor | Reasoning |
|---|---|---|
| EM and multiple scattering | `G4EmStandardPhysics_option4` | governs range mixing and scattering blur; high-accuracy option for proton and medical work |
| Extra EM | `G4EmExtraPhysics` | adds photon- and electron-nuclear processes |
| Decay | `G4DecayPhysics`, `G4RadioactiveDecayPhysics` | standard, low impact here |
| Hadronic | `G4HadronElasticPhysicsHP`, `G4HadronPhysicsQGSP_BIC_HP` | elastic and inelastic interactions |
| Other | `G4StoppingPhysics`, `G4IonPhysics`, `G4NeutronTrackingCut` | as in `QGSP_BIC_HP` |

**Production cut**: 0.7 mm (default). This is larger than the 0.5 mm pixel pitch; its effect
has not been studied.

A leaner option (EM option4 and decay only) exists in the `PhysicsList` constructor and was
not the default.

---

## 8. Scoring / Output

| Item | Value |
|---|---|
| Quantities scored | dose (`G4PSDoseDeposit3D`) and energy deposit (`G4PSEnergyDeposit3D`) per voxel, written in Geant4 internal units |
| Granularity | one 600 (rows, Y) × 200 (columns, X) matrix per quantity, object and energy |
| File naming | `dose_<CONFIG>_E<energy_MeV>.csv` and `edep_<CONFIG>_E<energy_MeV>.csv` |
| Directory structure | `output/<CONFIG>/` per geometry |
| Energy in file names | read from the `PERDI_ENERGY_MEV` environment variable; if unset, files are named `E-1.000` |
| Run control | `run_full_scan.sh` starts one single-threaded program per object and energy |
| Random seeds | set per run by the script: `1000 + n` and `500000 + n`, where `n = object index × 47 + energy index` (object order S0, S600, S300, S60, S30, S15, S10) |
| Metadata | `manifest.json` is overwritten by every run, so it describes only the last run written; it is not a record of the full scan |
| Statistics | 1×10⁶ primaries per energy in the final runs, set on the command line |

---

## 9. Decisions and Change History

1. **SA arbitrary shape**: not attempted (§5.3).
2. **Physics list**: `QGSP_BIC_HP` composition with EM option4 (§7).
3. **Z-axis standoffs**: as listed in §6.

- 2026-12-09: all steps now share the back face at Z = 0 (previously the front face at Z = −300 mm).
- 2026-12-13: document brought into line with the code used for the final runs.
