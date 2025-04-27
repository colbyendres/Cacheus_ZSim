#!/bin/bash

# Define the benchmark suites and their benchmarks
SPEC_BENCHMARKS=(
  bzip2 gcc mcf hmmer sjeng libquantum xalancbmk
  milc cactusADM leslie3d namd soplex calculix lbm
)

PARSEC_BENCHMARKS=(
  blackscholes bodytrack canneal fluidanimate #dedup
  freqmine streamcluster swaptions x264
)

# Define the 8 judge combinations
JUDGE_COMBOS=(
#  "LRU LFU"
#  "LRU Random"
#  "LFU Random"
#  "LRUSR LFU"
#  "LRU LFUCR"
#  "LRUSR LFUCR"
#  "LRUSR Random"
#  "LFUCR Random"
)

# Run for SPEC suite
for benchmark in "${SPEC_BENCHMARKS[@]}"; do
  for combo in "${JUDGE_COMBOS[@]}"; do
    read -r judge_A judge_B <<< "$combo"
    ./run_cacheus SPEC "$benchmark" "$judge_A" "$judge_B"
  done
done

# Run for PARSEC suite
for benchmark in "${PARSEC_BENCHMARKS[@]}"; do
  for combo in "${JUDGE_COMBOS[@]}"; do
    read -r judge_A judge_B <<< "$combo"
    ./run_cacheus PARSEC "$benchmark" "$judge_A" "$judge_B"
  done
done
