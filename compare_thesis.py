#!/usr/bin/env python3
"""Compare chi2 WEPL errors with thesis Tables 9 and 10 (Alaka, chapter 6).

Run in the project folder, next to analyze_pERDI.py, after the six analyses:
    python3 compare_thesis.py
Reads output/ and writes only results/compare_thesis.txt.
"""
import numpy as np

import analyze_pERDI as ap

LO, HI = 71.5, 288.5                      # thesis section 6.4 usable WEPL window (mm)
SHAPES = ("S600", "S300", "S60", "S30", "S15", "S10")
TABLE9 = {"S600": (0.2, 1.5), "S300": (0.2, 1.5), "S60": (0.4, 2.3),
          "S30": (0.3, 3.1), "S15": (0.4, 5.0), "S10": (0.0, 6.2)}
TABLE10 = {"S30": (0.6, 2.5), "S15": (0.0, 3.4), "S10": (-1.2, 2.4)}
EDGE_ROWS = {"S30": 6, "S15": 10, "S10": 20}   # total rows removed at each step edge
POOL = 10                                  # columns summed to mimic 10x the protons


def edge_mask(shape):
    """True for rows to keep: drops EDGE_ROWS rows centred on every inner step edge."""
    keep = np.ones(ap.N_VOXEL_Y, bool)
    per_step = ap.N_VOXEL_Y // ap.STEPS_FOR_CONFIG[shape]
    half = EDGE_ROWS[shape] // 2
    for edge in range(per_step, ap.N_VOXEL_Y, per_step):
        keep[edge - half:edge + half] = False
    return keep


def stats(wepl, shape, keep=None):
    truth = ap.true_wepl_per_row(shape)
    rows = (truth >= LO) & (truth <= HI)
    if keep is not None:
        rows &= keep
    err = wepl[rows] - truth[rows, None]
    return f"{err.mean():+5.1f} / {err.std():5.1f}"


def main():
    wepl, lib, _ = ap.build_calibration("output", "S0")
    inside = (wepl >= LO) & (wepl <= HI)
    wepl, lib = wepl[inside], lib[inside]

    lines = [f"mean / std of (predicted - true) in mm, true WEPL {LO}-{HI} mm, no filtering",
             f"{'shape':<6}{'your run':>16}{'pooled x10':>16}{'thesis':>16}"]
    edge_lines = ["", "after removing step-edge rows",
                  f"{'shape':<6}{'your run':>16}{'pooled x10':>16}{'thesis':>16}"]
    for shape in SHAPES:
        print(f"matching {shape} ...", flush=True)
        raw, _ = ap.load_erdf_cube(shape, "output", normalize=False)
        results = []
        for pool in (1, POOL):
            ny, nx, ne = raw.shape
            cube = raw.reshape(ny, nx // pool, pool, ne).sum(axis=2)
            peak = cube.max(axis=-1, keepdims=True)
            peak[peak == 0] = 1.0
            results.append(ap.estimate_wepl_map(cube / peak, wepl, lib))
        mu, sd = TABLE9[shape]
        lines.append(f"{shape:<6}" + "".join(f"{stats(r, shape):>16}" for r in results)
                     + f"{f'{mu:+5.1f} / {sd:5.1f}':>16}")
        if shape in EDGE_ROWS:
            mu, sd = TABLE10[shape]
            keep = edge_mask(shape)
            edge_lines.append(f"{shape:<6}" + "".join(f"{stats(r, shape, keep):>16}" for r in results)
                              + f"{f'{mu:+5.1f} / {sd:5.1f}':>16}")

    text = "\n".join(lines + edge_lines)
    print("\n" + text)
    import os
    os.makedirs("results", exist_ok=True)
    with open("results/compare_thesis.txt", "w") as f:
        f.write(text + "\n")


if __name__ == "__main__":
    main()
