# Proton Energy-Resolved Dose Imaging (pERDI) in Geant4

A Monte Carlo reproduction of the pERDI χ² method of Alaka et al. (2023): estimating
water-equivalent path length (WEPL) from the dose a single 2D detector records at
47 proton energies.

**Author:** Shaun Shoby, M.Sc. Physics
**Guide:** Dr. Rhine Kumar, Department of Physics, Cochin University of Science and Technology
**Internship:** May–June 2026

![Geant4 view of the water wedge and detector](docs/images/geant4_many_events.png)

## What it does

- A 100 × 300 × 1 mm water detector with 200 × 600 pixels sits behind a water object.
- One calibration wedge (S0) and six test staircases (S600 to S10) are irradiated at
  47 energies from 100 to 219 MeV, with 10⁶ protons per energy.
- Each pixel's dose-versus-energy curve is matched to the wedge library by χ² minimisation.

## Results

Mean / standard deviation of the WEPL error (mm) for true thicknesses of 71.5–288.5 mm,
without filtering:

| Object | This work (10⁶ protons) | This work, 10 columns pooled | Reference χ² (10⁷ protons) |
|---|---|---|---|
| S600 | +1.9 / 9.9  | +0.2 / 1.9 | +0.2 / 1.5 |
| S300 | +1.9 / 10.2 | +0.2 / 1.9 | +0.2 / 1.5 |
| S60  | +1.9 / 9.8  | +0.1 / 2.4 | +0.4 / 2.3 |
| S30  | +2.3 / 11.8 | +0.2 / 3.5 | +0.3 / 3.1 |
| S15  | +3.2 / 16.2 | +0.1 / 4.6 | +0.4 / 5.0 |
| S10  | +3.6 / 19.4 | −0.0 / 4.6 | +0.0 / 6.2 |

The pooled column sums 10 adjacent columns to imitate 10⁷ protons. It is an estimate, not a
10⁷ simulation. Reference values are from Alaka's PhD thesis. The method fails below about
65 mm because the lowest beam energy is 100 MeV.

![Estimated WEPL map and error for S10](results/wepl_S10.png)

## Layout

| Path | Contents |
|---|---|
| `main.cc`, `src/`, `include/` | Geant4 simulation |
| `macros/` | visualisation and single-run macros |
| `run_full_scan.sh` | runs all 329 simulations in parallel |
| `analyze_pERDI.py` | builds the WEPL maps and error statistics |
| `compare_thesis.py` | compares the errors with the thesis values |
| `results/` | WEPL maps, plots and statistics |
| `docs/` | project report and build specification |

## How to run

Tested setup: Ubuntu 24.04, Geant4 11.4.3, Python 3.13. Run everything from the repository root.

### 1. Build

Load your Geant4 environment (`source <geant4-install>/bin/geant4.sh`), then:

```bash
cmake -S . -B build
cmake --build build -j
```

### 2. Simulate

```bash
bash run_full_scan.sh one S0 0 10000   # quick test: one object, one energy
bash run_full_scan.sh 1000000 16       # full scan: 10⁶ protons, 16 runs at a time
```

The full scan took about 21 hours on an 8-core AMD Ryzen 7 5700U. It can be stopped and
restarted; finished runs are skipped. Raw dose files are written to `output/`, which is not
included in this repository.

### 3. Analyse

After the full scan:

```bash
python3 -m venv .venv && source .venv/bin/activate
pip install -r requirements.txt
for c in S600 S300 S60 S30 S15 S10; do python3 analyze_pERDI.py --config "$c"; done
python3 compare_thesis.py
```

These commands overwrite the files in `results/`.

## Documentation

- [Project report](docs/report.pdf)
- [Build specification](docs/instructions.md)

## Reference

B. G. Alaka, El H. Bentefour, B.-K. K. Teo and D. Samuel, "A comparative study of
machine-learning approaches in proton radiography using energy-resolved dose function",
*Physica Medica* 106 (2023) 102525.

## License

- Code: [MIT](LICENSE)
- Project report (`docs/report.pdf`): [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)
