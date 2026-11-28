#!/usr/bin/env python3
"""Complements partie A :
 - A.5 : effet des evanouissements rapides (UE fixe a 300 m, 5 graines)
 - A.6 : comparaison des algorithmes de handover (A2-A4, A3, aucun)"""
import re
import statistics as st
import sys
from pathlib import Path

RESULTS = Path(__file__).resolve().parent.parent / "resultats"
import matplotlib.pyplot as plt

sys.path.insert(0, str(Path(__file__).parent))
from lte_stats import FIG_DIR, lire_stats

R = RESULTS

# ======================= A.5 : fading =======================
EPOCH, T0, T1 = 0.1, 1.0, 10.0


def serie_dl(fichier):
    n = round((T1 - T0) / EPOCH)
    deb = [0.0] * n
    for d in lire_stats(fichier):
        i = round((d["start"] - T0) / EPOCH)
        if 0 <= i < n:
            deb[i] += d["RxBytes"] * 8 / EPOCH / 1e6
    return deb


noms = {"aucun": "Sans fading", "EPA_3kmph": "EPA (piéton, 3 km/h)", "EVA_60kmph": "EVA (véhicule, 60 km/h)"}
print("A.5 fading (UE fixe a 300 m, 5 graines)")
print(f"{'modele':<12} {'DL moy±et':>14} {'UL moy±et':>14} {'et DL/100ms':>12}")
for f in noms:
    dl, ul, var = [], [], []
    for r in range(1, 6):
        d = R / "A5_fading" / f"{f}_r{r}"
        m = re.search(r"dlMbps=(\S+) ulMbps=(\S+)", (d / "sortie.txt").read_text())
        dl.append(float(m.group(1)))
        ul.append(float(m.group(2)))
        var.append(st.pstdev(serie_dl(d / "DlRlcStats.txt")[2:]))
    print(f"{f:<12} {st.mean(dl):7.2f}±{st.stdev(dl):5.2f} {st.mean(ul):7.2f}±{st.stdev(ul):5.2f} "
          f"{st.mean(var):12.2f}")

fig, ax = plt.subplots(figsize=(10, 3.8))
coul = {"aucun": "#4a5568", "EPA_3kmph": "#2b6cb0", "EVA_60kmph": "#c05621"}
for f, nom in noms.items():
    s = serie_dl(R / "A5_fading" / f"{f}_r1" / "DlRlcStats.txt")
    t = [T0 + EPOCH * (i + 0.5) for i in range(len(s))]
    ax.plot(t, s, color=coul[f], lw=1.3, label=nom)
ax.set_xlabel("Temps (s)")
ax.set_ylabel("Débit DL (Mb/s, fenêtres de 100 ms)")
ax.set_ylim(0, 15)
ax.grid(alpha=0.3)
ax.legend(loc="upper right", ncol=3)
plt.tight_layout()
plt.savefig(FIG_DIR / "a5_fading.png", dpi=200)
print(FIG_DIR / "a5_fading.png")

# ======================= A.6 : algorithmes =======================
X0, V = 100.0, 20.0
# ordre de trace : la courbe rouge (erratique) en dessous des deux autres
algos = {"none": ("Aucun algorithme (RLF)", "#c53030"), "a3": ("A3-RSRP (3 dB, 256 ms)", "#2b6cb0"),
         "a2a4": ("A2-A4-RSRQ", "#2f855a")}
print("\nA.6 algorithmes de handover")
fig, ax = plt.subplots(figsize=(10, 4.2))
for a, (nom, c) in algos.items():
    d10 = R / "A6" / f"{a}_10M"
    thr = [l.split() for l in (d10 / "dl-throughput.txt").read_text().splitlines()[1:]]
    ax.plot([float(x[0]) for x in thr if float(x[0]) > 1], [float(x[1]) for x in thr if float(x[0]) > 1],
            color=c, lw=0.9, label=nom)
    ev = [l.split() for l in (d10 / "rrc-events.txt").read_text().splitlines()[1:]]
    for e in ev:
        if e[1] in ("START", "RLF"):
            ax.axvline(float(e[0]), color=c, ls="--", lw=1.2)
    perdus = re.search(r"perdus=(\d+)", (R / "A6" / f"{a}_2M" / "sortie.txt").read_text()).group(1)
    evs = ", ".join(f"{e[1]}@{float(e[0]):.2f}s(x={X0 + V * (float(e[0]) - 1):.0f}m)" for e in ev if e[1] != "CONNECTED" or float(e[0]) > 1)
    print(f"{a:<5} pertes CBR 2 Mb/s = {perdus:>4}   {evs}")
ax.set_xlabel("Temps (s)")
ax.set_ylabel("Débit DL (Mb/s, fenêtres de 50 ms)")
ax.set_ylim(0, 16)
ax.grid(alpha=0.3)
ax.legend(loc="lower left")
sec = ax.secondary_xaxis("top", functions=(lambda x: X0 + V * (x - 1), lambda p: 1 + (p - X0) / V))
sec.set_xlabel("Position de l'UE x (m)")
plt.tight_layout()
plt.savefig(FIG_DIR / "a6_comparaison_algos.png", dpi=200)
print(FIG_DIR / "a6_comparaison_algos.png")
