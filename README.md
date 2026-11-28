# TP3 – Simulation LTE/EPC sous ns-3 (Partie A)

Étude d'un réseau 4G LTE/EPC avec ns-3.48 (module `lte`) : architecture EPC et tunnels
GTP-U, débit en fonction de la distance et de la mobilité, puis handover X2 entre deux eNodeB.

## Contenu

| Dossier | Contenu |
|---|---|
| `ns3/` | Programmes ns-3 : `tp3-a1-ping.cc` (A.1), `tp3-a-lte.cc` (A.3–A.5), `tp3-a6-handover.cc` (A.6) |
| `scripts/` | Lancement des campagnes (`run_*.sh`) et tracé des figures (`fig_*.py`) |
| `rapport/` | Compte rendu (`compte_rendu_tp3_partieA.pdf`), source LaTeX et figures |
| `commandes.md` | Commandes pour lancer chaque scénario |

## Principaux résultats

- **A.1** – RTT UE ↔ RemoteHost ≈ 35 ms, trafic ICMP encapsulé dans GTP-U
- **A.3** – Débit saturé ≈ 17,5 Mb/s (DL) / 18,3 Mb/s (UL) sur 25 RB
- **A.4–A.5** – Chute du débit avec la distance et la vitesse de l'UE (effet Doppler)
- **A.6** – Handover X2 (A2-A4-RSRQ) en 4,2 ms avec 4 paquets perdus, contre 350 sans algorithme

## Reproduire

```bash
cp ns3/*.cc ~/ns-allinone-3.48/ns-3.48/scratch/
cd ~/ns-allinone-3.48/ns-3.48 && ./ns3 build
./ns3 run "tp3-a-lte --distance=300"
```

Campagnes complètes (sorties dans `resultats/`, non versionné) :

```bash
NS3_DIR=~/ns-allinone-3.48/ns-3.48 ./scripts/run_a4.sh
python3 scripts/fig_a4_distance.py
```

Le rapport se recompile avec `cd rapport && pdflatex compte_rendu_tp3_partieA.tex`.
