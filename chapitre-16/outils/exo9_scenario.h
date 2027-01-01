// exo9_scenario.h : la suite d'actions de l'exercice 9, jouee par le banc.
// Le scenario est ecrit a la main (simulation) ; le journal, lui, est ecrit par
// le code de historique.h a chaque action, pas a la main.
#pragma once

#include <cstdio>
#include <string>
#include <vector>

#include "historique.h"   // a copier a cote de ce fichier

struct Scenario {
    plan::Plan monde;
    plan::Historique histoire;
    std::vector<std::string> journal;
    uint32_t idA = 0;
    uint32_t idB = 0;
    uint32_t idC = 0;
    int suivante = 0;

    static int NbActions() {
        return 16;
    }

    void Noter(const std::string& action) {
        journal.push_back(plan::LigneJournal(action, monde, histoire));
    }

    // Joue l'action numero k (de 0 a 15).
    void Jouer(int k) {
        plan::Element e;
        switch (k) {
        case 0:
            e.ax = -150; e.az = -100; e.bx = 50; e.bz = -100;
            idA = histoire.Poser(monde, e);
            Noter("POSER");
            break;
        case 1:
            e.ax = 50; e.az = -100; e.bx = 50; e.bz = 100;
            idB = histoire.Poser(monde, e);
            Noter("POSER");
            break;
        case 2:
            e.ax = -150; e.az = 100; e.bx = 50; e.bz = 100;
            idC = histoire.Poser(monde, e);
            Noter("POSER");
            break;
        case 3:
            histoire.Deplacer(monde, idB, 50, 0);
            Noter("DEPLACER");
            break;
        case 4:
            histoire.Supprimer(monde, idA);
            Noter("SUPPRIMER");
            break;
        case 5:
        case 6:
        case 7:
            Noter(histoire.Annuler(monde) ? "ANNULER" : "ANNULER_REFUSE");
            break;
        case 8:
            Noter(histoire.Refaire(monde) ? "REFAIRE" : "REFAIRE_REFUSE");
            break;
        case 9:
            e.ax = -100; e.az = 0; e.bx = 100; e.bz = 0;
            histoire.Poser(monde, e);
            Noter("POSER");
            break;
        case 10:
            Noter(histoire.Refaire(monde) ? "REFAIRE" : "REFAIRE_REFUSE");
            break;
        default:
            Noter(histoire.Annuler(monde) ? "ANNULER" : "ANNULER_REFUSE");
            break;
        }
    }
};
