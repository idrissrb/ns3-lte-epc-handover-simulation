#!/usr/bin/env python3
"""Figure A.6 : RSRP des deux cellules et debit DL autour du handover."""
import sys
from pathlib import Path

RESULTS = Path(__file__).resolve().parent.parent / "resultats"
import matplotlib.pyplot as plt

sys.path.insert(0, str(Path(__file__).parent))
from lte_stats import FIG_DIR

A6 = Path(sys.argv[1] if len(sys.argv) > 1 else str(RESULTS) + "/A6/a2a4_10M")
X0, V = 100.0, 20.0  # depart et vitesse de l'UE (doivent correspondre a la simulation)


def lire(f):
    return [l.split() for l in (A6 / f).read_text().splitlines()[1:] if l.strip()]


meas = lire("ue-meas.txt")
thr = [(float(a), float(b)) for a, b in lire("dl-throughput.txt")]
ev = lire("rrc-events.txt")
t_ho_start = [float(e[0]) for e in ev if e[1] == "START"]
t_ho_end = [float(e[0]) for e in ev if e[1] == "END_OK"]

fig, (ax1, ax2, ax3) = plt.subplots(3, 1, figsize=(10, 9),
                                    gridspec_kw={"height_ratios": [1.2, 1, 1]})
coul = {"1": "#2b6cb0", "2": "#c05621"}
for cid in ("1", "2"):
    pts = [(float(m[0]), float(m[2])) for m in meas if m[1] == cid and float(m[0]) > 1]
    ax1.plot([p[0] for p in pts], [p[1] for p in pts], color=coul[cid], label=f"RSRP eNB{cid} (épais = cellule servante)")
    # partie ou cette cellule est la cellule servante, en trait epais
    serv = [(float(m[0]), float(m[2])) for m in meas if m[1] == cid and m[4] == "1" and float(m[0]) > 1]
    ax1.plot([p[0] for p in serv], [p[1] for p in serv], color=coul[cid], lw=4, alpha=0.35)
ax1.set_ylabel("RSRP (dBm)")
ax1.legend(loc="lower center")

t = [p[0] for p in thr if p[0] > 1]
d = [p[1] for p in thr if p[0] > 1]
ax2.plot(t, d, color="#2f855a", lw=0.8, label="Débit DL (fenêtres de 50 ms)")
ax2.legend(loc="lower right")
ax2.set_ylabel("Débit DL (Mb/s)")
ax2.set_xlabel("Temps (s)")

for ax in (ax1, ax2):
    for th in t_ho_start:
        ax.axvline(th, color="red", ls="--", lw=1.2)
    ax.grid(alpha=0.3)
    sec = ax.secondary_xaxis("top", functions=(lambda x: X0 + V * (x - 1), lambda p: 1 + (p - X0) / V))
    sec.set_xlabel("Position de l'UE x (m)" if ax is ax1 else "")
if t_ho_start:
    ax1.annotate(f"handover\nt = {t_ho_start[0]:.2f} s", xy=(t_ho_start[0], ax1.get_ylim()[1] - 3),
                 xytext=(t_ho_start[0] + 3, ax1.get_ylim()[1] - 6), color="red",
                 arrowprops=dict(arrowstyle="->", color="red"))

# Zoom +-1 s autour du handover
if t_ho_start:
    th = t_ho_start[0]
    z = [(a, b) for a, b in thr if th - 1 <= a <= th + 1]
    ax3.step([a for a, _ in z], [b for _, b in z], where="post", color="#2f855a")
    ax3.axvspan(th, t_ho_end[0] if t_ho_end else th, color="red", alpha=0.3)
    ax3.axvline(th, color="red", ls="--", lw=1.2)
    ax3.set_title(f"Zoom ±1 s : procédure de handover {1000 * (t_ho_end[0] - th):.1f} ms "
                  f"(HandoverStart → HandoverEndOk)")
    ax3.set_xlabel("Temps (s)")
    ax3.set_ylabel("Débit DL (Mb/s)")
    ax3.grid(alpha=0.3)

plt.tight_layout()
sortie = FIG_DIR / "a6_handover.png"
plt.savefig(sortie, dpi=200)
print(sortie)
