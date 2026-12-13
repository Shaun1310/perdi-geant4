#!/bin/bash
# run_full_scan.sh  (run from the my_exp folder)
#
# Full scan:  bash run_full_scan.sh [primaries] [parallel_jobs]
# One run:    bash run_full_scan.sh one <config> <energy_index> [primaries]
#
# Runs many single-threaded simulations side by side (default 15).
# Safe to stop and restart: finished runs are skipped.

set -e

CONFIGS=(S0 S600 S300 S60 S30 S15 S10)
NUM_ENERGIES=47

check_build() {
  if [[ ! -x ./build/pERDI_sim ]]; then
    echo "ERROR: ./build/pERDI_sim not found." >&2; exit 1
  fi
  if ! grep -q 'idx = i \* kNy + j' src/RunAction.cc; then
    echo "ERROR: src/RunAction.cc still has the old voxel numbering. Fix it first." >&2; exit 1
  fi
  if [[ src/RunAction.cc -nt build/pERDI_sim ]]; then
    echo "ERROR: rebuild first: cmake --build build -j 15" >&2; exit 1
  fi
}

run_one() {
  local CFG=$1 i=$2 PRIMARIES=$3
  local c n=-1
  for c in "${!CONFIGS[@]}"; do
    if [[ ${CONFIGS[$c]} == "$CFG" ]]; then n=$(( c * NUM_ENERGIES + i )); fi
  done
  if (( n < 0 )); then echo "ERROR: unknown config ${CFG}" >&2; return 1; fi

  local E DOSE EDEP DONE LOG MAC
  E=$(awk -v idx="$i" 'BEGIN { printf "%.3f", 100.0 + (idx * (119.0 / 46.0)) }')
  DOSE="output/${CFG}/dose_${CFG}_E${E}.csv"
  EDEP="output/${CFG}/edep_${CFG}_E${E}.csv"
  DONE="output/${CFG}/.done_v2_E${E}_N${PRIMARIES}"
  LOG="logs/${CFG}_E${E}.log"
  MAC="macros/jobs/${CFG}_E${E}.mac"

  if [[ -f $DONE && -s $DOSE && -s $EDEP ]]; then
    echo "  -> Skipping ${CFG} ${E} MeV (already done)"; return 0
  fi

  mkdir -p "output/${CFG}" logs macros/jobs
  rm -f "$DOSE" "$EDEP" "output/${CFG}/.done_v2_E${E}_N"*

  # Each run gets its own random seeds (runs start in the same second)
  cat > "$MAC" <<MACRO
/run/initialize
/pERDI/geometry/config ${CFG}
/pERDI/gun/energyIndex ${i}
/random/setSeeds $(( 1000 + n )) $(( 500000 + n ))
/run/beamOn ${PRIMARIES}
MACRO

  local START=$SECONDS
  if ! PERDI_ENERGY_MEV=$E G4FORCE_RUN_MANAGER_TYPE=Serial ./build/pERDI_sim "$MAC" > "$LOG" 2>&1 \
     || grep -qE 'COMMAND NOT FOUND|Batch is interrupted' "$LOG" \
     || [[ ! -s $DOSE || ! -s $EDEP ]]; then
    echo "  !! FAILED ${CFG} ${E} MeV, see ${LOG}" >&2; return 1
  fi
  touch "$DONE"
  echo "  -> Completed ${CFG} ${E} MeV in $(( SECONDS - START )) s"
}

if [[ $1 == one ]]; then
  check_build
  run_one "$2" "$3" "${4:-1000000}"
  exit
fi

if [[ $1 == _job ]]; then
  run_one "$2" "$3" "$4"
  exit
fi

PRIMARIES=${1:-1000000}
JOBS=${2:-15}
check_build
echo "Starting full scan: $(( ${#CONFIGS[@]} * NUM_ENERGIES )) runs, ${PRIMARIES} primaries each, ${JOBS} at a time."

if for CFG in "${CONFIGS[@]}"; do
     for ((i=0; i<NUM_ENERGIES; i++)); do echo "$CFG $i $PRIMARIES"; done
   done | xargs -P "$JOBS" -n 3 bash "$0" _job
then
  echo "Sweep complete."
else
  echo "Some runs FAILED. Check logs/, then run the same command again." >&2
  exit 1
fi
