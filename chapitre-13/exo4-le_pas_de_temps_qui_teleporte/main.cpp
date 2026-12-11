#include <iostream>

int main() {
    long long vitesse = 0, defaut = 0;
    int n = 0;
    if (!(std::cin >> vitesse >> defaut >> n)) n = 0;
    int bornes = 0;
    long long total = 0;
    for (int i = 0; i < n; ++i) {
        long long pas = 0;
        if (!(std::cin >> pas)) break;
        bool borne = false;
        if (pas < 0 || pas > 250000) {
            pas = defaut;  // le pas de remplacement n'est pas verifie
            borne = true;
            ++bornes;
        }
        const long long distance = vitesse * pas / 1000000;
        total += distance;
        std::cout << pas << ' ' << distance << ' ' << (borne ? "BORNE" : "OK") << '\n';
    }
    std::cout << "BORNES " << bornes << '\n';
    std::cout << "TOTAL " << total << '\n';
    return 0;
}
