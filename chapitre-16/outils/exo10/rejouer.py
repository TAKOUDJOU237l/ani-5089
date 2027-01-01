#!/usr/bin/env python3
"""rejouer.py : lance livrer.py quatre fois et copie chaque sortie dans son fichier.

Usage (depuis n'importe ou) :
    python rejouer.py DOSSIER_DE_SORTIE

Les sorties sont celles de livrer.py, sans rien y ajouter. L'appareil est simule
par les fichiers adb_*.txt (ce sont des sorties d'adb devices capturees) ; si adb
est installe et qu'un casque est branche, remplacez --appareils-fichier par rien.
"""
import os
import subprocess
import sys
import tempfile

ICI = os.path.dirname(os.path.abspath(__file__))
LIVRER = os.path.join(ICI, "..", "..", "exo10-le_script_qu_on_met_en_defaut_expres", "livrer.py")


def lancer(arguments, sortie):
    r = subprocess.run(
        [sys.executable, LIVRER] + arguments, capture_output=True, text=True, encoding="utf-8"
    )
    with open(sortie, "w", encoding="ascii", newline="\n") as f:
        f.write(r.stdout)
    print(sortie, "<- code de sortie", r.returncode)


def main():
    dossier = sys.argv[1]
    os.makedirs(dossier, exist_ok=True)
    # une cle hors de tout depot
    cle = os.path.join(tempfile.mkdtemp(), "cle-de-signature.keystore")
    open(cle, "w").close()
    un = os.path.join(ICI, "adb_un.txt")
    zero = os.path.join(ICI, "adb_zero.txt")

    lancer(["--config", "Debug", "--cle", cle, "--appareils-fichier", un],
           os.path.join(dossier, "refus-config.txt"))
    lancer(["--config", "Release", "--appareils-fichier", un],
           os.path.join(dossier, "refus-cle.txt"))
    lancer(["--config", "Release", "--cle", cle, "--appareils-fichier", zero],
           os.path.join(dossier, "refus-appareil.txt"))
    lancer(["--config", "Release", "--cle", cle, "--appareils-fichier", un],
           os.path.join(dossier, "passe.txt"))


main()
