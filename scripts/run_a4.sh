#!/bin/bash
RESULTS="$(cd "$(dirname "$0")/.." && pwd)/resultats"
NS3="${NS3_DIR:-$HOME/ns-allinone-3.48/ns-3.48}"
# A.4 : balayage de la distance UE-eNodeB (UE fixe), 4 simulations en parallele
BIN=$NS3/build/scratch/ns3.48-tp3-a-lte-default
OUT=$RESULTS/A4
mkdir -p $OUT
run_one() {
    d=$1
    mkdir -p $OUT/d$d && cd $OUT/d$d
    $2 --distance=$d --simTime=4 > sortie.txt 2>&1
}
export -f run_one; export OUT
echo 50 100 200 300 400 500 600 700 800 900 1000 1200 1500 2000 | tr ' ' '\n' | xargs -P4 -I{} bash -c "run_one {} $BIN"
grep -h RESULT $OUT/d*/sortie.txt | sort -t= -k3 -n
