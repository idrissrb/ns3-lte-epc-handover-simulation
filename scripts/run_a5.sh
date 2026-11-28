#!/bin/bash
RESULTS="$(cd "$(dirname "$0")/.." && pwd)/resultats"
NS3="${NS3_DIR:-$HOME/ns-allinone-3.48/ns-3.48}"
# A.5 : UE en RandomWalk2d, 5 vitesses x 5 graines, 8 simulations en parallele
BIN=$NS3/build/scratch/ns3.48-tp3-a-lte-default
OUT=$RESULTS/A5
mkdir -p $OUT
run_one() {
    v=$1; r=$2
    mkdir -p $OUT/v${v}_r$r && cd $OUT/v${v}_r$r
    $BIN --mobility=walk --speed=$v --run=$r --area=700 --simTime=60 > sortie.txt 2>&1
}
export -f run_one; export OUT BIN
for v in 1 3 10 20 30; do for r in 1 2 3 4 5; do echo "$v $r"; done; done | xargs -P8 -n2 bash -c 'run_one $0 $1'
grep -h RESULT $OUT/*/sortie.txt | sort -t= -k4 -n
