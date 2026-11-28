#!/usr/bin/env python3
"""Figure A.3 : debit RLC descendant et montant en fonction du temps."""
import sys
from pathlib import Path

RESULTS = Path(__file__).resolve().parent.parent / "resultats"
import matplotlib.pyplot as plt

sys.path.insert(0, str(Path(__file__).parent))
from lte_stats import debit_par_intervalle, FIG_DIR

dossier = Path(sys.argv[1] if len(sys.argv) > 1 else str(RESULTS) + "/A3")
tdl, dl = debit_par_intervalle(dossier / "DlRlcStats.txt")
tul, ul = debit_par_intervalle(dossier / "UlRlcStats.txt")

fig, ax = plt.subplots(figsize=(9, 4.5))
ax.plot(tdl, dl, "-o", ms=3, label=f"Downlink (moy. {sum(dl)/len(dl):.1f} Mb/s)", color="#2b6cb0")
ax.plot(tul, ul, "-s", ms=3, label=f"Uplink (moy. {sum(ul)/len(ul):.1f} Mb/s)", color="#c05621")
ax.set_xlabel("Temps (s)")
ax.set_ylabel("Débit RLC reçu (Mb/s)")
ax.set_xlim(0, max(tdl + tul) + 0.5)
ax.set_ylim(0, max(dl + ul) * 1.2)
ax.grid(alpha=0.3)
ax.legend(loc="lower right")
plt.tight_layout()
sortie = FIG_DIR / "a3_debit_temps.png"
plt.savefig(sortie, dpi=200)
print(sortie)
