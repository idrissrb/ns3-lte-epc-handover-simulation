#!/usr/bin/env python3
"""Figure A.5 : effet de la vitesse (RandomWalk2d) sur le debit moyen et la stabilite.
Pour chaque vitesse : 5 graines -> moyenne et ecart-type."""
import re
import statistics as st
import sys
from pathlib import Path

RESULTS = Path(__file__).resolve().parent.parent / "resultats"
import matplotlib.pyplot as plt

sys.path.insert(0, str(Path(__file__).parent))
from lte_stats import FIG_DIR, lire_stats

A5 = Path(str(RESULTS) + "/A5")
EPOCH, T0, T1 = 0.1, 1.0, 60.0


def serie_debit(fichier):
    """Debit (Mb/s) par intervalle de 0,1 s, en comptant 0 pour les intervalles absents."""
    n = round((T1 - T0) / EPOCH)
    deb = [0.0] * n
    for d in lire_stats(fichier):
        i = round((d["start"] - T0) / EPOCH)
        if 0 <= i < n:
            deb[i] += d["RxBytes"] * 8 / EPOCH / 1e6
    return deb


def distances(fichier):
    t, dist = [], []
    for l in Path(fichier).read_text().splitlines()[1:]:
        c = l.split()
        t.append(float(c[0]))
        dist.append(float(c[3]))
    return t, dist


res = {}  # vitesse -> liste de dict par graine
for d in sorted(A5.glob("v*_r*")):
    m = re.search(r"speed=(\S+) run=(\S+) dlMbps=(\S+) ulMbps=(\S+)", (d / "sortie.txt").read_text())
    v = float(m.group(1))
    dl = serie_debit(d / "DlRlcStats.txt")
    _, dist = distances(d / "position.txt")
    dmax = 17.0  # debit max DL de la cellule (A.3)
    res.setdefault(v, []).append({
        "dl": float(m.group(3)), "ul": float(m.group(4)),
        # instabilite : % du temps ou le debit DL tombe sous 50 % du maximum
        "degrade": 100 * sum(x < 0.5 * dmax for x in dl) / len(dl),
        "dist_moy": st.mean(dist), "dist_max": max(dist),
    })

vit = sorted(res)


def moy_et(cle):
    return [st.mean(r[cle] for r in res[v]) for v in vit], [st.stdev(r[cle] for r in res[v]) for v in vit]


dl_m, dl_s = moy_et("dl")
ul_m, ul_s = moy_et("ul")
dg_m, dg_s = moy_et("degrade")
dm_m, dm_s = moy_et("dist_moy")
dx_m, _ = moy_et("dist_max")

print(f"{'v(m/s)':>6} {'DL moy±et':>14} {'UL moy±et':>14} {'%t degrade':>12} {'dist moy':>10} {'dist max':>9}")
for i, v in enumerate(vit):
    print(f"{v:6.0f} {dl_m[i]:7.2f}±{dl_s[i]:5.2f} {ul_m[i]:7.2f}±{ul_s[i]:5.2f} "
          f"{dg_m[i]:6.1f}±{dg_s[i]:4.1f} {dm_m[i]:10.0f} {dx_m[i]:9.0f}")

# ---- Figure 1 : bilan par vitesse
fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(12, 4.5))
ax1.errorbar(vit, dl_m, yerr=dl_s, fmt="-o", capsize=4, label="Downlink", color="#2b6cb0")
ax1.errorbar(vit, ul_m, yerr=ul_s, fmt="-s", capsize=4, label="Uplink", color="#c05621")
ax1.set_xlabel("Vitesse de l'UE (m/s)")
ax1.set_ylabel("Débit moyen (Mb/s)")
ax1.set_title("Débit moyen (5 graines, moyenne ± écart-type)")
ax1.set_ylim(0, 20)
ax1.grid(alpha=0.3)
ax1.legend()
ax2.errorbar(vit, dg_m, yerr=[[min(m, e) for m, e in zip(dg_m, dg_s)], dg_s], fmt="-o", capsize=4, color="#9b2c2c", label="% temps DL < 50 % du max")
ax2.set_xlabel("Vitesse de l'UE (m/s)")
ax2.set_ylabel("% du temps en débit dégradé", color="#9b2c2c")
ax2.set_title("Stabilité et distance explorée")
ax2.set_ylim(bottom=0)
ax2.grid(alpha=0.3)
ax3 = ax2.twinx()
ax3.plot(vit, dx_m, "--^", color="#2f855a", label="distance max atteinte")
ax3.set_ylabel("Distance max à l'eNodeB (m)", color="#2f855a")
plt.tight_layout()
plt.savefig(FIG_DIR / "a5_vitesse_bilan.png", dpi=200)
print(FIG_DIR / "a5_vitesse_bilan.png")

# ---- Figure 2 : exemple temporel (lent vs rapide), debit DL et distance
fig, axes = plt.subplots(2, 1, figsize=(10, 6), sharex=True)
for ax, nom, titre in ((axes[0], "v1_r5", "v = 1 m/s"), (axes[1], "v30_r5", "v = 30 m/s")):
    dl = serie_debit(A5 / nom / "DlRlcStats.txt")
    t = [T0 + EPOCH * (i + 0.5) for i in range(len(dl))]
    tp, dist = distances(A5 / nom / "position.txt")
    ax.plot(t, dl, color="#2b6cb0", lw=1, label="Débit DL")
    ax.set_ylabel("Débit DL (Mb/s)", color="#2b6cb0")
    ax.set_ylim(0, 20)
    ax.set_title(f"{titre} (graine 5)")
    ax.grid(alpha=0.3)
    axd = ax.twinx()
    axd.plot(tp, dist, color="#2f855a", lw=1.5, ls="--")
    axd.set_ylabel("Distance (m)", color="#2f855a")
    axd.set_ylim(0, 1000)
axes[1].set_xlabel("Temps (s)")
plt.tight_layout()
plt.savefig(FIG_DIR / "a5_exemple_temporel.png", dpi=200)
print(FIG_DIR / "a5_exemple_temporel.png")
