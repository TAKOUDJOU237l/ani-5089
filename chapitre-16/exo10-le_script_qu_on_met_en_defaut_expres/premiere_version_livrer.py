# Premiere version, gardee pour reproduire l'erreur : ne retire PAS les sequences de couleur.
import sys


def compter_appareils(texte):
    n = 0
    for ligne in texte.splitlines():
        if ligne.strip() == "" or ligne.startswith("List of"):
            continue
        n += 1
    return n


texte = open(sys.argv[1], encoding="utf-8").read()
print("appareils comptes :", compter_appareils(texte))
