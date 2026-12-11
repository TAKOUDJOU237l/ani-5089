#include <iostream>
#include <string>

int main() {
    int n = 0;
    if (!(std::cin >> n)) n = 0;
    long long total = 0;
    int tresForts = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long secondes = 0;
        if (!(std::cin >> nom >> secondes)) break;
        std::string niveau = "INCONNU";
        long long poids = 0;
        if (nom == "TOURNER_LA_TETE" || nom == "MARCHER") {
            niveau = "NUL";
            poids = 0;
        } else if (nom == "VITESSE_CONSTANTE") {
            niveau = "FAIBLE";
            poids = 1;
        } else if (nom == "ACCELERER" || nom == "MONTER_DESCENDRE") {
            niveau = "FORT";
            poids = 3;
        } else if (nom == "TOURNER_A_LA_MANETTE" || nom == "DEPLACE_SANS_LE_VOULOIR") {
            niveau = "TRES_FORT";
            poids = 8;
            ++tresForts;
        }
        const long long score = secondes * poids;
        total += score;
        std::cout << nom << ' ' << niveau << ' ' << score << '\n';
    }
    std::cout << "TOTAL " << total << '\n';
    std::cout << "TRES FORTS " << tresForts << '\n';
    return 0;
}
