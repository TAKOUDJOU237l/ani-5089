// Compte les cubes à dessiner en ignorant ses propres paquets.
#include <iostream>
#include <set>
#include <string>

int main() {
    std::string moi;
    int n = 0;
    std::cin >> moi >> n;
    std::set<std::string> vus;
    int mesPaquets = 0;
    for (int i = 0; i < n; ++i) {
        std::string expediteur;
        std::cin >> expediteur;
        if (expediteur == moi) { // le filtre vient avant tout autre test
            ++mesPaquets;
            std::cout << expediteur << " MOI\n";
        } else if (vus.insert(expediteur).second) {
            std::cout << expediteur << " DESSINE\n";
        } else {
            std::cout << expediteur << " DEJA VU\n";
        }
    }
    const int participants = (int)vus.size();
    std::cout << "PARTICIPANTS " << participants << '\n';
    std::cout << "CUBES " << participants * 3 << '\n'; // une tête et deux mains
    std::cout << "MES PAQUETS " << mesPaquets << '\n';
    return 0;
}
