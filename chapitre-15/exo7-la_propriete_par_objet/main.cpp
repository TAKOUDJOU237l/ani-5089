// Propriété par objet : saisir demande la propriété, lâcher la rend à l'hôte.
#include <iostream>
#include <map>
#include <string>

int main() {
    std::string hote;
    int n = 0;
    std::cin >> hote >> n;
    std::map<std::string, std::string> proprietaire;  // objets rencontrés
    int refus = 0;
    for (int i = 1; i <= n; ++i) {
        std::string acteur;
        std::string action;
        std::string objet;
        std::cin >> acteur >> action >> objet;
        auto it = proprietaire.find(objet);
        if (it == proprietaire.end()) {
            it = proprietaire.emplace(objet, hote).first;  // d'abord à l'hôte : libre
        }
        std::string &prop = it->second;
        std::string verdict;
        if (action == "SAISIR") {
            if (prop == acteur) {  // on possède déjà : testé avant "libre", même pour l'hôte
                verdict = "DEJA A VOUS";
                ++refus;
            } else if (prop == hote) {
                verdict = "ACCORDE";
                prop = acteur;
            } else {
                verdict = "TENU PAR " + prop;
                ++refus;
            }
        } else if (prop == acteur) {
            verdict = "RENDU";
            prop = hote;
        } else {
            verdict = "PAS A VOUS";
            ++refus;
        }
        std::cout << i << ' ' << acteur << ' ' << action << ' ' << objet << ' ' << verdict << '\n';
    }
    int libres = 0;
    for (const auto &kv : proprietaire) {
        if (kv.second == hote) {
            ++libres;
        }
    }
    std::cout << "REFUS " << refus << '\n';
    std::cout << "LIBRES " << libres << '\n';
    return 0;
}
