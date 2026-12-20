#include <iostream>
#include <string>

int main() {
    long long minimale = 0;
    int n = 0;
    if (!(std::cin >> minimale >> n)) n = 0;
    int planchers = 0, dangereux = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long distance = 0;
        if (!(std::cin >> nom >> distance)) break;
        const long long retenue = distance > minimale ? distance : minimale;
        const long long avec = retenue != 0 ? minimale * 1000 / retenue : 0;
        const bool infini = (distance == 0);
        const long long sans = infini ? 0 : minimale * 1000 / distance;
        const bool plancher = distance < minimale;
        if (plancher) ++planchers;
        if (infini || sans >= 10000) ++dangereux;
        std::cout << nom << ' ' << avec << ' ';
        if (infini) std::cout << "INFINI"; else std::cout << sans;
        std::cout << ' ' << (plancher ? "PLANCHER" : "OK") << '\n';
    }
    std::cout << "PLANCHERS " << planchers << '\n';
    std::cout << "DANGEREUX " << dangereux << '\n';
    return 0;
}
