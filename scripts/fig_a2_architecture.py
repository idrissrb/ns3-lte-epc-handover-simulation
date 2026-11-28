#!/usr/bin/env python3
"""Figure A.2 : architecture LTE/EPC simulee dans ns-3 (adresses observees en A.1)."""
import os
import sys
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch

fig, ax = plt.subplots(figsize=(13, 5.2))
ax.set_xlim(0, 13)
ax.set_ylim(0, 5.2)
ax.axis("off")

BLEU, VERT, ORANGE, GRIS = "#2b6cb0", "#2f855a", "#c05621", "#4a5568"


def boite(x, y, w, h, titre, sous_titre, couleur):
    ax.add_patch(FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0.05",
                                fc=couleur, ec="black", lw=1.2, alpha=0.9))
    ax.text(x + w / 2, y + h / 2 + 0.15, titre, ha="center", va="center",
            fontsize=12, weight="bold", color="white")
    ax.text(x + w / 2, y + h / 2 - 0.22, sous_titre, ha="center", va="center",
            fontsize=8.5, color="white")


y0, h = 3.0, 1.0
noeuds = {
    "UE": (0.2, "UE", "7.0.0.2", GRIS),
    "ENB": (2.4, "eNodeB", "radio + PDCP/RLC/MAC/PHY", BLEU),
    "SGW": (5.4, "SGW", "ancrage mobilité", VERT),
    "PGW": (8.0, "PGW", "passerelle 7.0.0.1", VERT),
    "RH": (10.8, "Remote Host", "1.0.0.2", GRIS),
}
w = {"UE": 1.4, "ENB": 1.9, "SGW": 1.6, "PGW": 1.6, "RH": 1.9}
for k, (x, t, st, c) in noeuds.items():
    boite(x, y0, w[k], h, t, st, c)
boite(5.4, 0.5, 1.6, 0.9, "MME", "signalisation", ORANGE)


def lien(x1, x2, y, nom, detail, style="-", couleur="black"):
    ax.annotate("", xy=(x2, y), xytext=(x1, y),
                arrowprops=dict(arrowstyle="<->", lw=2, ls=style, color=couleur))
    ax.text((x1 + x2) / 2, y + 0.18, nom, ha="center", fontsize=10, weight="bold", color=couleur)
    ax.text((x1 + x2) / 2, y - 0.3, detail, ha="center", fontsize=8, color=couleur)


ym = y0 + h / 2
lien(1.65, 2.35, ym, "Uu", "radio", style=(0, (2, 2)))
lien(4.35, 5.35, ym, "S1-U", "GTP-U\n10.0.0.x")
lien(7.05, 7.95, ym, "S5", "GTP-U\n14.0.0.x")
lien(9.65, 10.75, ym, "SGi", "IP en clair\n1.0.0.x")

# Plan de controle
ax.annotate("", xy=(5.6, 1.45), xytext=(3.35, 2.95),
            arrowprops=dict(arrowstyle="<->", lw=1.6, ls="--", color=ORANGE))
ax.text(3.9, 2.0, "S1-MME", fontsize=10, weight="bold", color=ORANGE)
ax.annotate("", xy=(6.2, 1.45), xytext=(6.2, 2.95),
            arrowprops=dict(arrowstyle="<->", lw=1.6, ls="--", color=ORANGE))
ax.text(6.3, 2.05, "S11\nGTP-C · 13.0.0.x", fontsize=8.5, color=ORANGE, weight="bold")

# Accolades E-UTRAN / EPC
ax.plot([0.2, 4.3], [4.35, 4.35], color=BLEU, lw=2)
ax.text(2.25, 4.5, "E-UTRAN (LteHelper)", ha="center", fontsize=11, color=BLEU, weight="bold")
ax.plot([5.4, 9.6], [4.35, 4.35], color=VERT, lw=2)
ax.text(7.5, 4.5, "EPC (PointToPointEpcHelper)", ha="center", fontsize=11, color=VERT, weight="bold")
ax.text(11.75, 4.5, "Internet", ha="center", fontsize=11, color=GRIS, weight="bold")

# Legende
ax.plot([8.6, 9.2], [1.1, 1.1], color="black", lw=2)
ax.text(9.3, 1.1, "plan usager (données)", va="center", fontsize=9)
ax.plot([8.6, 9.2], [0.7, 0.7], color=ORANGE, lw=2, ls="--")
ax.text(9.3, 0.7, "plan de contrôle (signalisation)", va="center", fontsize=9)

plt.tight_layout()
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from lte_stats import FIG_DIR
sortie = str(FIG_DIR / "a2_architecture_epc.png")

os.makedirs(os.path.dirname(sortie), exist_ok=True)
plt.savefig(sortie, dpi=200)
print(sortie)
