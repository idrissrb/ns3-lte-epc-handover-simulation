#!/usr/bin/env python3
"""Lecture des fichiers de traces LTE de ns-3 (DlRlcStats.txt, UlRlcStats.txt, ...).

Format RLC/PDCP (une ligne par intervalle d'echantillonnage et par porteuse) :
  start end CellId IMSI RNTI LCID nTxPDUs TxBytes nRxPDUs RxBytes delay ...

Usage en ligne de commande (resume rapide d'un dossier de resultats) :
  python3 lte_stats.py ../resultats/A1
"""
import sys
from pathlib import Path


def lire_stats(fichier):
    """Retourne une liste de dict (une entree par ligne de donnees)."""
    lignes = Path(fichier).read_text().splitlines()
    entete = lignes[0].lstrip("% ").split()
    donnees = []
    for l in lignes[1:]:
        champs = l.split()
        if not champs:
            continue
        # les noms de colonnes "stdDev/min/max" sont dupliques : on garde les 12 premieres
        d = {}
        for nom, val in zip(entete[:12], champs[:12]):
            d[nom] = float(val)
        donnees.append(d)
    return donnees


def debit_par_intervalle(fichier, imsi=None, lcid=None):
    """Debit recu (Mb/s) par intervalle : RxBytes*8 / (end-start).
    Retourne (temps_milieu, debit_Mbps) ; plusieurs porteuses du meme intervalle sont sommees."""
    agg = {}
    for d in lire_stats(fichier):
        if imsi is not None and d["IMSI"] != imsi:
            continue
        if lcid is not None and d["LCID"] != lcid:
            continue
        cle = (d["start"], d["end"])
        agg[cle] = agg.get(cle, 0.0) + d["RxBytes"]
    t, debit = [], []
    for (s, e), rx in sorted(agg.items()):
        t.append((s + e) / 2)
        debit.append(rx * 8 / (e - s) / 1e6)
    return t, debit


if __name__ == "__main__":
    dossier = Path(sys.argv[1] if len(sys.argv) > 1 else ".")
    for nom in ("DlRlcStats.txt", "UlRlcStats.txt", "DlPdcpStats.txt", "UlPdcpStats.txt"):
        f = dossier / nom
        if not f.exists():
            continue
        t, deb = debit_par_intervalle(f)
        moy = sum(deb) / len(deb) if deb else 0
        print(f"{nom:16s} {len(deb):4d} intervalles  debit moyen = {moy * 1000:8.2f} kb/s")


# Dossier ou sont enregistrees toutes les figures du compte rendu
FIG_DIR = Path(__file__).resolve().parent.parent / "rapport" / "figures_partieA"
