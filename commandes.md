# TP3 — Commandes pour la validation

Toujours se placer d'abord dans ns-3 :

```bash
cd ~/ns-allinone-3.48/ns-3.48
```

Ajouter `--vis` après les guillemets pour ouvrir PyViz (ex. `./ns3 run "tp3-a6-handover" --vis`).

---

## Partie A — LTE

### A.1 — Ping UE ↔ RemoteHost (RTT ≈ 35 ms)
```bash
./ns3 run "tp3-a1-ping --distance=100"
./ns3 run "tp3-a1-ping --distance=100 --pcap=1"     # captures pcap (SGi, S5, S11, S1-U)
wireshark tp3-a1-1-1.pcap &                          # filtre : gtp  (ICMP encapsulé dans GTP-U)
```

### A.3 — Débit LTE saturé (DL ≈ 17,5 / UL ≈ 18,3 Mb/s, 25 RB)
```bash
./ns3 run "tp3-a-lte --distance=100 --pathloss=friis"
```

### A.4 — Effet de la distance (UE fixe)
```bash
./ns3 run "tp3-a-lte --distance=300"     # DL ≈ 9,2 Mb/s
./ns3 run "tp3-a-lte --distance=1000"    # UL coupé
./ns3 run "tp3-a-lte --distance=1500"    # DL coupé
bash scripts/run_a4.sh   # balayage complet 50 → 2000 m
```

### A.5 — Effet de la vitesse (RandomWalk)
```bash
./ns3 run "tp3-a-lte --mobility=walk --speed=20 --area=700 --simTime=60 --run=1"
./ns3 run "tp3-a-lte --distance=300 --simTime=10 --fading=EPA_3kmph"    # piéton  → DL ≈ 6,1
./ns3 run "tp3-a-lte --distance=300 --simTime=10 --fading=EVA_60kmph"   # véhicule → DL ≈ 3,9
bash scripts/run_a5.sh   # 5 vitesses × 5 graines
```

### A.6 — Handover entre 2 eNB (HO à t = 22 s, x = 520 m)
```bash
./ns3 run "tp3-a6-handover"                          # A2-A4 par défaut
./ns3 run "tp3-a6-handover --hoAlgo=a3 --dlRate=2"   # HO plus tard (24,5 s), 27 pertes
./ns3 run "tp3-a6-handover --hoAlgo=none --dlRate=2" # pas de HO → coupure RLF à 27,6 s
```

---

## Utile

```bash
./ns3 run "tp3-a-lte --PrintHelp"    # liste des options d'un programme
cd rapport && latexmk -pdf compte_rendu_tp3_partieA.tex
```
