#include <algorithm>
#include <iostream>
#include <string>

// Ordres de dessin d'une trame stereo, avec et sans instanciation.
int main() {
    int n = 0;
    std::cin >> n;
    long long economises = 0;
    int suspectes = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long objets = 0, groupes = 0, elimines = 0;
        std::cin >> nom >> objets >> groupes >> elimines;
        const long long restants = std::max(0LL, objets - elimines);
        const long long sans = restants * 2;
        const long long avec = std::min(groupes, restants) * 2;
        const bool absentes = elimines == 0;
        if (absentes) ++suspectes;
        economises += sans - avec;
        std::cout << nom << " " << restants << " " << sans << " " << avec << " "
                  << (absentes ? "AABB ABSENTES" : "OK") << "\n";
    }
    std::cout << "ECONOMISES " << economises << "\n";
    std::cout << "SUSPECTES " << suspectes << "\n";
    return 0;
}
