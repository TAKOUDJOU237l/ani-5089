#include <iostream>
#include <string>

int main() {
    int n = 0;
    if (!(std::cin >> n)) n = 0;
    int derobent = 0, bien = 0;
    for (int i = 0; i < n; ++i) {
        std::string info, nature, ancrage;
        if (!(std::cin >> info >> nature >> ancrage)) break;
        std::string recommande = "INCONNU";
        if (nature == "LIEU") recommande = "MONDE";
        else if (nature == "EMPORTE") recommande = "CORPS";
        else if (nature == "CONSULTE") recommande = "MAIN";
        else if (nature == "ALERTE_BREVE") recommande = "TETE";
        std::string verdict;
        if (recommande == "INCONNU") {
            verdict = "INCONNU";
        } else if (ancrage == recommande) {
            verdict = "OK";
            ++bien;
        } else if (ancrage == "TETE") {
            verdict = "SE DEROBE";
            ++derobent;
        } else {
            verdict = "MAUVAIS ANCRAGE";
        }
        std::cout << info << ' ' << recommande << ' ' << verdict << '\n';
    }
    std::cout << "SE DEROBENT " << derobent << '\n';
    std::cout << "BIEN PLACEES " << bien << '\n';
    return 0;
}
