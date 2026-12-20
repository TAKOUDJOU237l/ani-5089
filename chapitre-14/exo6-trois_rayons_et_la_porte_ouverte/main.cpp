#include <iostream>
#include <string>

int main() {
    int n = 0;
    if (!(std::cin >> n)) n = 0;
    int partiels = 0, sauts = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        int centre = 0, haut = 0, cote = 0;
        long long volume = 0;
        if (!(std::cin >> nom >> centre >> haut >> cote >> volume)) break;
        const int bloques = (centre != 0) + (haut != 0) + (cote != 0);
        const long long occlusion = bloques * 1000 / 3;
        const long long resultat = volume * (1000 - occlusion) / 1000;
        const long long unRayon = centre != 0 ? 1000 : 0;
        const char *verdict = "PARTIEL";
        if (bloques == 0) verdict = "LIBRE";
        else if (bloques == 3) verdict = "OCCLUS";
        else ++partiels;
        long long ecart = occlusion - unRayon;
        if (ecart < 0) ecart = -ecart;
        if (ecart > 333) ++sauts;
        std::cout << nom << ' ' << occlusion << ' ' << resultat << ' ' << unRayon << ' ' << verdict << '\n';
    }
    std::cout << "PARTIELS " << partiels << '\n';
    std::cout << "SAUTS " << sauts << '\n';
    return 0;
}
