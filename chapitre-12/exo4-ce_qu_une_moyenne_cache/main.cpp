#include <algorithm>
#include <iostream>
#include <vector>

// Cinq nombres au lieu d'un : moyenne, mediane, maximum, depassements, pire suite.
int main() {
    long long budget = 0;
    int n = 0;
    std::cin >> budget >> n;
    std::vector<long long> durees;
    for (int i = 0; i < n; ++i) {
        long long d = 0;
        std::cin >> d;
        durees.push_back(d);
    }
    long long moyenne = 0, mediane = 0, maximum = 0;
    long long depassements = 0, pireSuite = 0;
    if (!durees.empty()) {
        long long somme = 0;
        long long suite = 0;
        for (long long d : durees) {
            somme += d;
            maximum = std::max(maximum, d);
            if (d > budget) {
                ++depassements;
                ++suite;
                pireSuite = std::max(pireSuite, suite);
            } else {
                suite = 0;
            }
        }
        moyenne = somme / static_cast<long long>(durees.size());
        std::vector<long long> triees = durees;  // on trie une copie
        std::sort(triees.begin(), triees.end());
        const size_t m = triees.size();
        mediane = (m % 2 == 1) ? triees[m / 2] : (triees[m / 2 - 1] + triees[m / 2]) / 2;
    }
    std::cout << "MOYENNE " << moyenne << "\n";
    std::cout << "MEDIANE " << mediane << "\n";
    std::cout << "MAXIMUM " << maximum << "\n";
    std::cout << "DEPASSEMENTS " << depassements << "\n";
    std::cout << "PIRE SUITE " << pireSuite << "\n";
    return 0;
}
