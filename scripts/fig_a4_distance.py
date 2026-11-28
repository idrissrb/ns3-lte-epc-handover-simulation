#!/usr/bin/env python3
"""Figure A.4 : debit DL/UL et RSRP/SINR en fonction de la distance UE-eNodeB."""
import math
import re
import sys
from pathlib import Path

RESULTS = Path(__file__).resolve().parent.parent / "resultats"
import matplotlib.pyplot as plt

sys.path.insert(0, str(Path(__file__).parent))
from lte_stats import FIG_DIR

A4 = Path(str(RESULTS) + "/A4")


def rsrp_sinr_moyens(fichier):
    """DlRsrpSinrStats.txt : colonnes time cellId IMSI RNTI rsrp(W) sinr(lineaire).
    Retourne (RSRP moyen en dBm, SINR moyen en dB) apres l'attachement (t > 1 s)."""
    rsrp, sinr = [], []
    for l in Path(fichier).read_text().splitlines()[1:]:
        c = l.split()
        if len(c) >= 6 and float(c[0]) > 1.0:
            rsrp.append(float(c[4]))
            sinr.append(float(c[5]))
    if not rsrp:
        return None, None
    r = sum(rsrp) / len(rsrp)
    s = sum(sinr) / len(sinr)
    return 10 * math.log10(r * 1000), 10 * math.log10(s)


lignes = []
for d in A4.glob("d*"):
    res = (d / "sortie.txt").read_text()
    m = re.search(r"distance=(\S+).*dlMbps=(\S+) ulMbps=(\S+)", res)
    rsrp, sinr = rsrp_sinr_moyens(d / "DlRsrpSinrStats.txt")
    lignes.append((float(m.group(1)), float(m.group(2)), float(m.group(3)), rsrp, sinr))
lignes.sort()

print(f"{'dist(m)':>8} {'DL(Mb/s)':>9} {'UL(Mb/s)':>9} {'RSRP(dBm)':>10} {'SINR(dB)':>9}")
for d, dl, ul, r, s in lignes:
    rs = f"{r:10.1f}" if r is not None else f"{'-':>10}"
    ss = f"{s:9.1f}" if s is not None else f"{'-':>9}"
    print(f"{d:8.0f} {dl:9.2f} {ul:9.2f} {rs} {ss}")

dist = [l[0] for l in lignes]
fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(12, 4.5))
ax1.plot(dist, [l[1] for l in lignes], "-o", label="Downlink", color="#2b6cb0")
ax1.plot(dist, [l[2] for l in lignes], "-s", label="Uplink", color="#c05621")
ax1.set_xlabel("Distance UE – eNodeB (m)")
ax1.set_ylabel("Débit reçu (Mb/s)")
ax1.set_title("Débit en fonction de la distance")
ax1.grid(alpha=0.3)
ax1.legend()

ok = [l for l in lignes if l[3] is not None]
ax2.plot([l[0] for l in ok], [l[3] for l in ok], "-o", color="#2f855a", label="RSRP")
ax2.set_xlabel("Distance UE – eNodeB (m)")
ax2.set_ylabel("RSRP (dBm)", color="#2f855a")
ax2.set_title("RSRP et SINR en fonction de la distance")
ax2.grid(alpha=0.3)
ax3 = ax2.twinx()
ax3.plot([l[0] for l in ok], [l[4] for l in ok], "--^", color="#6b46c1", label="SINR")
ax3.set_ylabel("SINR (dB)", color="#6b46c1")
plt.tight_layout()
sortie = FIG_DIR / "a4_debit_rsrp_distance.png"
plt.savefig(sortie, dpi=200)
print(sortie)
