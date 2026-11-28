#!/bin/bash
RESULTS="$(cd "$(dirname "$0")/.." && pwd)/resultats"
NS3="${NS3_DIR:-$HOME/ns-allinone-3.48/ns-3.48}"
# Complements partie A : A.6 (3 algorithmes de handover) et A.5 (evanouissements rapides)
HO=$NS3/build/scratch/ns3.48-tp3-a6-handover-default
LTE=$NS3/build/scratch/ns3.48-tp3-a-lte-default
R=$RESULTS
jobs=()
for algo in a2a4 a3 none; do for rate in 10 2; do
  jobs+=("mkdir -p $R/A6/${algo}_${rate}M && cd $R/A6/${algo}_${rate}M && $HO --hoAlgo=$algo --dlRate=$rate > sortie.txt 2>&1")
done; done
for f in aucun EPA_3kmph EVA_60kmph; do for r in 1 2 3 4 5; do
  opt=""; [ $f != aucun ] && opt="--fading=$f"
  jobs+=("mkdir -p $R/A5_fading/${f}_r$r && cd $R/A5_fading/${f}_r$r && $LTE --distance=300 --simTime=10 --run=$r $opt > sortie.txt 2>&1")
done; done
printf '%s\n' "${jobs[@]}" | xargs -P8 -I{} bash -c "{}"
