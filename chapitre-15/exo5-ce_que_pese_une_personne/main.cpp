// Débit réseau d'une salle partagée : on envoie des poses, pas des images.
#include <iostream>
#include <string>

int main() {
    long long octetsPose = 0, poses = 0, entete = 0;
    int n = 0;
    std::cin >> octetsPose >> poses >> entete >> n;
    const long long poids = octetsPose * poses + entete; // calculé une seule fois
    long long maximum = 0, minimum = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long personnes = 0, cadence = 0;
        std::cin >> nom >> personnes >> cadence;
        const long long debit = poids * personnes * cadence;
        const long long centiemes = debit * 100 / 1024; // on multiplie avant de diviser
        std::cout << nom << ' ' << poids << ' ' << debit << ' ' << centiemes << '\n';
        if (i == 0 || debit > maximum) maximum = debit;
        if (i == 0 || debit < minimum) minimum = debit;
    }
    std::cout << "MAXIMUM " << (n > 0 ? maximum : 0) << '\n';
    std::cout << "RAPPORT " << ((n > 0 && minimum != 0) ? maximum * 100 / minimum : 0) << '\n';
    return 0;
}
