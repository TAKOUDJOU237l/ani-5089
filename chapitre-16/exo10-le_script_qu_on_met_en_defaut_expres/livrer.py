#!/usr/bin/env python3
"""livrer.py : verifie avant de livrer un paquet, et NE FAIT RIEN par defaut.

Les controles sont ranges par cout de la faute, du plus grave au plus benin.
Le script s'arrete au premier controle bloquant qui echoue : celui qui lit le
message n'en lira qu'un.

    1. configuration     : une configuration de mise au point livree rend malade
    2. cle donnee        : un paquet non signe ne s'installe pas
    3. cle hors du depot : une cle commitee est compromise pour toujours
    4. un appareil       : aucun (rien a qui livrer) ou plusieurs (lequel ?)
    5. journal de portage (remarque, ne bloque pas)

Par defaut il montre ce qu'il ferait. Le mode qui agit s'ecrit en toutes lettres :
    --livrer-pour-de-vrai
"""
import argparse
import os
import re
import subprocess
import sys

COULEUR = re.compile(r"\x1b\[[0-9;?]*[A-Za-z]")


def sans_couleur(texte):
    # la sortie d'un autre outil peut porter des sequences de couleur : on les retire d'abord
    return COULEUR.sub("", texte)


def lire_appareils(fichier):
    if fichier:
        with open(fichier, encoding="utf-8") as f:
            brut = f.read()
    else:
        brut = subprocess.run(["adb", "devices"], capture_output=True, text=True).stdout
    appareils = []
    for ligne in sans_couleur(brut).splitlines():
        champs = ligne.split()
        if len(champs) == 2 and champs[1] == "device":
            appareils.append(champs[0])
    return appareils


def suivi_par_git(depot, chemin):
    try:
        r = subprocess.run(
            ["git", "-C", depot, "ls-files", "--error-unmatch", chemin],
            capture_output=True,
            text=True,
        )
    except OSError:
        return False
    return r.returncode == 0


def dans_le_depot(depot, chemin):
    depot = os.path.abspath(depot)
    chemin = os.path.abspath(chemin)
    try:
        return os.path.commonpath([depot, chemin]) == depot
    except ValueError:
        return False


def arret(message):
    print("ARRET " + message)
    print("Rien n'a ete fait.")
    return 1


def main():
    p = argparse.ArgumentParser(description="Controles avant livraison.")
    p.add_argument("--config", default="Debug", help="Release ou Debug")
    p.add_argument("--cle", default="", help="chemin de la cle de signature")
    p.add_argument("--depot", default=".", help="racine du depot git")
    p.add_argument("--appareils-fichier", default="", help="sortie d'adb devices, deja capturee")
    p.add_argument("--journal", default="journal-portage.md", help="journal de portage")
    p.add_argument("--paquet", default="", help="paquet a installer")
    p.add_argument("--livrer-pour-de-vrai", action="store_true", help="le seul mode qui agit")
    a = p.parse_args()

    # 1. la faute la plus couteuse : la configuration
    if a.config != "Release":
        return arret("configuration : " + a.config + " au lieu de Release")
    print("OK configuration Release")

    # 2. pas de cle, pas de paquet signe
    if a.cle == "" or not os.path.isfile(a.cle):
        return arret("sans cle : aucune cle de signature donnee ou fichier introuvable")
    print("OK cle donnee")

    # 3. une cle dans le depot est compromise pour toujours
    if suivi_par_git(a.depot, os.path.abspath(a.cle)):
        return arret("cle dans le depot : la cle est suivie par git, l'historique la garde")
    print("OK cle hors du depot")
    if dans_le_depot(a.depot, a.cle):
        print("REMARQUE la cle est dans le dossier du depot sans etre suivie : ajoutez-la a .gitignore")

    # 4. l'appareil : un seul
    appareils = lire_appareils(a.appareils_fichier or None)
    if len(appareils) == 0:
        return arret("aucun appareil : rien n'est branche")
    if len(appareils) > 1:
        return arret("plusieurs appareils : " + str(len(appareils)) + " branches, lequel viser ?")
    print("OK un appareil : " + appareils[0])

    # 5. remarque : ne bloque jamais
    if not os.path.isfile(a.journal):
        print("REMARQUE journal de portage absent : " + a.journal)

    if not a.livrer_pour_de_vrai:
        print("PASSE")
        print("Rien n'a ete fait : mode par defaut. Pour livrer, relancez avec --livrer-pour-de-vrai")
        return 0

    if a.paquet == "":
        return arret("paquet : --paquet est obligatoire avec --livrer-pour-de-vrai")
    print("PASSE")
    print("ACTION adb install -r " + a.paquet)
    return subprocess.run(["adb", "-s", appareils[0], "install", "-r", a.paquet]).returncode


if __name__ == "__main__":
    sys.exit(main())
