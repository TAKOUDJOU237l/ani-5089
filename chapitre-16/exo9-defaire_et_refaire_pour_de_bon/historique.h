// historique.h : un historique a deux piles, pour annuler et refaire.
//
// Une commande porte l'etat d'AVANT et l'etat d'APRES de l'element qu'elle
// touche. Annuler remet l'etat d'avant, refaire remet l'etat d'apres : aucune
// des deux n'a besoin de "deviner" l'inverse de l'action.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace plan {

// Un element du monde : que des nombres, jamais de pointeur.
// L'identifiant est stable : il n'est jamais reutilise, meme apres une annulation.
struct Element {
    uint32_t id = 0;
    int ax = 0;   // premier coin, en centimetres
    int az = 0;
    int bx = 0;   // second coin, en centimetres
    int bz = 0;
};

struct Plan {
    std::vector<Element> elements;
    uint32_t prochainId = 1;
};

// Une commande : ce qui existait avant, ce qui existe apres.
struct Commande {
    std::string nom;
    uint32_t id = 0;
    int index = 0;            // place de l'element dans la liste
    bool avantPresent = false;
    Element avant;
    bool apresPresent = false;
    Element apres;
};

class Historique {
public:
    // A appeler au debut de chaque execution : rien a refaire au depart.
    void Demarrer() {
        defaites.clear();
    }

    uint32_t Poser(Plan& plan, Element e) {
        e.id = plan.prochainId;
        plan.prochainId++;
        Commande c;
        c.nom = "POSER";
        c.id = e.id;
        c.index = (int)plan.elements.size();
        c.avantPresent = false;
        c.apresPresent = true;
        c.apres = e;
        Appliquer(plan, c, true);
        Enregistrer(c);
        return e.id;
    }

    bool Deplacer(Plan& plan, uint32_t id, int dx, int dz) {
        int i = Chercher(plan, id);
        if (i < 0) {
            return false;
        }
        Commande c;
        c.nom = "DEPLACER";
        c.id = id;
        c.index = i;
        c.avantPresent = true;
        c.avant = plan.elements[i];
        c.apresPresent = true;
        c.apres = c.avant;
        c.apres.ax += dx;
        c.apres.bx += dx;
        c.apres.az += dz;
        c.apres.bz += dz;
        Appliquer(plan, c, true);
        Enregistrer(c);
        return true;
    }

    bool Supprimer(Plan& plan, uint32_t id) {
        int i = Chercher(plan, id);
        if (i < 0) {
            return false;
        }
        Commande c;
        c.nom = "SUPPRIMER";
        c.id = id;
        c.index = i;
        c.avantPresent = true;
        c.avant = plan.elements[i];
        c.apresPresent = false;
        Appliquer(plan, c, true);
        Enregistrer(c);
        return true;
    }

    // Refuse (faux) s'il n'y a rien a annuler.
    bool Annuler(Plan& plan) {
        if (faites.empty()) {
            return false;
        }
        Commande c = faites.back();
        faites.pop_back();
        Appliquer(plan, c, false);
        defaites.push_back(c);
        return true;
    }

    // Refuse (faux) s'il n'y a rien a refaire.
    bool Refaire(Plan& plan) {
        if (defaites.empty()) {
            return false;
        }
        Commande c = defaites.back();
        defaites.pop_back();
        Appliquer(plan, c, true);
        faites.push_back(c);
        return true;
    }

    int NbFaites() const {
        return (int)faites.size();
    }

    int NbDefaites() const {
        return (int)defaites.size();
    }

private:
    std::vector<Commande> faites;
    std::vector<Commande> defaites;

    // Toute action neuve vide la pile de refaire : l'avenir annule n'existe plus.
    void Enregistrer(const Commande& c) {
        faites.push_back(c);
        defaites.clear();
    }

    static int Chercher(const Plan& plan, uint32_t id) {
        for (size_t i = 0; i < plan.elements.size(); i++) {
            if (plan.elements[i].id == id) {
                return (int)i;
            }
        }
        return -1;
    }

    // en avant : on installe l'etat d'apres ; sinon on remet l'etat d'avant.
    static void Appliquer(Plan& plan, const Commande& c, bool enAvant) {
        bool present = enAvant ? c.apresPresent : c.avantPresent;
        const Element& e = enAvant ? c.apres : c.avant;
        int i = Chercher(plan, c.id);
        if (!present) {
            if (i >= 0) {
                plan.elements.erase(plan.elements.begin() + i);
            }
            return;
        }
        if (i >= 0) {
            plan.elements[i] = e;
            return;
        }
        int place = c.index;
        if (place > (int)plan.elements.size()) {
            place = (int)plan.elements.size();
        }
        plan.elements.insert(plan.elements.begin() + place, e);
    }
};

// Une ligne du journal : action : POSER, elements : 3, faites : 3, defaites : 0
inline std::string LigneJournal(const std::string& action, const Plan& plan,
                                const Historique& h) {
    return "action : " + action + ", elements : " + std::to_string(plan.elements.size()) +
           ", faites : " + std::to_string(h.NbFaites()) +
           ", defaites : " + std::to_string(h.NbDefaites());
}

}  // namespace plan
