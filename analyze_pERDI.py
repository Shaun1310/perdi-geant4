#!/usr/bin/env python3
"""
analyze_pERDI.py
================
Turns the raw dose_<config>_E<energy>.csv files written by RunAction.cc into
ERDF cubes, a chi2-minimized WEPL map, and comparison stats against the
known geometry - i.e. reproduces the paper's Section 2 / Eq. (1) pipeline
(Alaka et al., Physica Medica 106 (2023) 102525) on top of your simulation
output, with no dependence on the Geant4 Qt viewer.

Expected input layout (as written by RunAction::WriteDoseCSV):
    <base>/<CONFIG>/dose_<CONFIG>_E<energy>.csv   (600 rows x 200 cols, no header)
    <base>/<CONFIG>/manifest.json                 (optional, not required here)

Usage
-----
    python3 analyze_pERDI.py --config S30 --calib-config S0 --base output --outdir results
    python3 analyze_pERDI.py --config S10 --trim-edges 20   # drop range-mixed rows, cf. paper Table 3

Requires: numpy, scipy (for cdist). matplotlib is optional (plots skipped if absent).
"""

import argparse
import glob
import os
import re

import numpy as np

# ---------------------------------------------------------------------------
# Geometry constants - MUST match DetectorConstruction.cc exactly.
# ---------------------------------------------------------------------------
STEPS_FOR_CONFIG = {
    "S0": 3000,   # kSmoothWedgeSteps - fine-stepped stand-in for a smooth wedge
    "S600": 600,
    "S300": 300,
    "S60": 60,
    "S30": 30,
    "S15": 15,
    "S10": 10,
    # "SA" is not implemented in DetectorConstruction.cc yet.
}

OBJECT_SPAN_Y = 300.0   # mm, kObjectSpanY
DET_HALF_Y = 150.0      # mm, kDetHalfY
N_VOXEL_Y = 600          # kNVoxelY  (rows, along the wedge gradient)
N_VOXEL_X = 200          # kNVoxelX  (columns, uniform across the wedge)


def row_y_centers():
    """Y-coordinate (mm) of each detector row's center, matching kDetHalfY/kNVoxelY."""
    pitch = 2.0 * DET_HALF_Y / N_VOXEL_Y  # 0.5 mm
    return -DET_HALF_Y + (np.arange(N_VOXEL_Y) + 0.5) * pitch


def true_wepl_per_row(config):
    """
    Ground-truth WEPL (mm) at each detector row's Y position, replicating
    DetectorConstruction::BuildImagedObject's step function exactly:
        thickness(k) = (k+1) * dY,   dY = OBJECT_SPAN_Y / N_steps(config)
    Used both to build the S0 calibration WEPL axis and to score other configs.
    """
    if config not in STEPS_FOR_CONFIG:
        raise ValueError(f"Unknown config '{config}' (SA is not implemented in the sim yet).")
    n_steps = STEPS_FOR_CONFIG[config]
    dy = OBJECT_SPAN_Y / n_steps
    y = row_y_centers()
    k = np.floor((y + OBJECT_SPAN_Y / 2.0) / dy).astype(int)
    k = np.clip(k, 0, n_steps - 1)
    return (k + 1) * dy


def _energy_from_filename(path):
    m = re.search(r"_E([\d.]+)\.csv$", os.path.basename(path))
    if not m:
        raise ValueError(f"Could not parse energy from filename: {path}")
    return float(m.group(1))


def load_erdf_cube(config, base="output", normalize=True):
    """
    Loads every dose_<config>_E*.csv for a config, stacks them in energy
    order, and returns a per-pixel-normalized ERDF cube of shape
    (N_VOXEL_Y, N_VOXEL_X, n_energies) - matches Fig. 2's ERDF construction.
    """
    pattern = os.path.join(base, config, f"dose_{config}_E*.csv")
    files = sorted(glob.glob(pattern), key=_energy_from_filename)
    if not files:
        raise FileNotFoundError(f"No dose CSVs found matching {pattern}")

    energies = np.array([_energy_from_filename(f) for f in files])
    stack = np.stack([np.loadtxt(f, delimiter=",") for f in files])  # (nE, 600, 200)

    if stack.shape[1:] != (N_VOXEL_Y, N_VOXEL_X):
        raise ValueError(
            f"CSV grid shape {stack.shape[1:]} does not match expected "
            f"({N_VOXEL_Y}, {N_VOXEL_X}) - check kNVoxelY/kNVoxelX in DetectorConstruction.cc"
        )

    erdf = np.moveaxis(stack, 0, -1)  # (600, 200, nE)
    if not normalize:
        return erdf, energies
    peak = erdf.max(axis=-1, keepdims=True)
    peak[peak == 0] = 1.0  # avoid divide-by-zero for dead/empty pixels
    return erdf / peak, energies


def build_calibration(base="output", calib_config="S0"):
    """
    Builds the ERDF calibration library from the smooth-wedge config.
    Paper footnote 2: average dose over all pixels sharing the same WEPL
    (here, all X-columns in a row) before matching, to cut noise.
    """
    erdf, energies = load_erdf_cube(calib_config, base, normalize=False)
    calib_erdf = erdf.mean(axis=1)  # (600, nE) - average over X
    peak = calib_erdf.max(axis=-1, keepdims=True)
    peak[peak == 0] = 1.0
    calib_erdf = calib_erdf / peak
    calib_wepl = true_wepl_per_row(calib_config)  # (600,)
    return calib_wepl, calib_erdf, energies


def estimate_wepl_map(erdf_cube, calib_wepl, calib_erdf):
    """
    Chi2-minimization WEPL estimate, Eq. (1) in the paper, evaluated row by
    row (vectorized over X and over the calibration library per row) to
    keep memory bounded.
    """
    from scipy.spatial.distance import cdist

    n_y, n_x, n_e = erdf_cube.shape
    wepl_map = np.zeros((n_y, n_x))
    for j in range(n_y):
        measured = erdf_cube[j]  # (n_x, n_e)
        chi2 = cdist(measured, calib_erdf, "sqeuclidean") / n_e  # (n_x, n_calib)
        best_idx = np.argmin(chi2, axis=1)
        wepl_map[j] = calib_wepl[best_idx]
    return wepl_map


def summarize(wepl_map, config, trim_edge_rows=0):
    """Mean/std of (predicted - true) WEPL, mm - directly comparable to paper Table 2/3."""
    true_row = true_wepl_per_row(config)
    true_map = np.repeat(true_row[:, None], wepl_map.shape[1], axis=1)
    diff = wepl_map - true_map
    if trim_edge_rows:
        diff = diff[trim_edge_rows:-trim_edge_rows, :]
    return float(np.mean(diff)), float(np.std(diff)), diff


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--config", required=True, help="config to analyze, e.g. S30")
    ap.add_argument("--calib-config", default="S0", help="config used to build the calibration library (default: S0)")
    ap.add_argument("--base", default="output", help="root folder containing <config>/dose_*.csv (default: output)")
    ap.add_argument("--outdir", default="results", help="where to write wepl_map csv/plots (default: results)")
    ap.add_argument("--trim-edges", type=int, default=0,
                     help="rows to drop near step edges before computing stats, "
                          "to exclude range-mixed pixels (paper Table 3)")
    args = ap.parse_args()

    os.makedirs(args.outdir, exist_ok=True)

    calib_wepl, calib_erdf, calib_energies = build_calibration(args.base, args.calib_config)
    print(f"Calibration ({args.calib_config}): {len(calib_wepl)} WEPL entries, "
          f"{calib_energies.min():.1f}-{calib_energies.max():.1f} MeV across {len(calib_energies)} energies, "
          f"WEPL range {calib_wepl.min():.2f}-{calib_wepl.max():.2f} mm")

    erdf_cube, energies = load_erdf_cube(args.config, args.base)
    if len(energies) != len(calib_energies) or not np.allclose(energies, calib_energies):
        print("WARNING: energy lists differ between config and calibration run - check manifest.json for both.")

    wepl_map = estimate_wepl_map(erdf_cube, calib_wepl, calib_erdf)
    out_csv = os.path.join(args.outdir, f"wepl_map_{args.config}.csv")
    np.savetxt(out_csv, wepl_map, delimiter=",", fmt="%.3f")
    print(f"Wrote {out_csv}  (shape {wepl_map.shape})")

    mu, sigma, diff = summarize(wepl_map, args.config, trim_edge_rows=args.trim_edges)
    print(f"{args.config}: mean(pred-true) = {mu:+.2f} mm, std = {sigma:.2f} mm  "
          f"(cf. paper Table 2, trim_edges={args.trim_edges})")

    stats_path = os.path.join(args.outdir, f"stats_{args.config}.txt")
    with open(stats_path, "w") as f:
        f.write(f"config={args.config}\ncalib_config={args.calib_config}\n"
                 f"trim_edges={args.trim_edges}\nmean_diff_mm={mu:.4f}\nstd_diff_mm={sigma:.4f}\n")
    print(f"Wrote {stats_path}")

    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt

        true_row = true_wepl_per_row(args.config)
        true_map = np.repeat(true_row[:, None], wepl_map.shape[1], axis=1)
        full_diff = wepl_map - true_map

        fig, axes = plt.subplots(1, 2, figsize=(11, 4.5))
        im0 = axes[0].imshow(wepl_map, aspect="auto", cmap="viridis", origin="lower")
        axes[0].set_title(f"Predicted WEPL map ({args.config})")
        axes[0].set_xlabel("X pixel")
        axes[0].set_ylabel("Y pixel (wedge gradient axis)")
        plt.colorbar(im0, ax=axes[0], label="WEPL (mm)")

        im1 = axes[1].imshow(full_diff, aspect="auto", cmap="coolwarm", origin="lower", vmin=-15, vmax=15)
        axes[1].set_title("Predicted - true (mm)")
        axes[1].set_xlabel("X pixel")
        plt.colorbar(im1, ax=axes[1], label="Diff (mm)")

        plt.tight_layout()
        png_path = os.path.join(args.outdir, f"wepl_{args.config}.png")
        plt.savefig(png_path, dpi=150)
        print(f"Wrote {png_path}")
    except ImportError:
        print("matplotlib not installed - skipping plots (pip install matplotlib --break-system-packages)")


if __name__ == "__main__":
    main()
