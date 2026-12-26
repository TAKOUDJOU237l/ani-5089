// Applique ou jette chaque pose selon son numéro de trame, par expéditeur.
#include <iostream>
#include <map>
#include <string>

int main() {
    long long n = 0;
    if (!(std::cin >> n)) n = 0;
    std::map<std::string, long long> dernier; // dernier numéro appliqué, 0 au départ
    long long appliques = 0, jetes = 0;
    for (long long i = 1; i <= n; ++i) {
        std::string expediteur;
        long long numero = 0;
        std::cin >> expediteur >> numero;
        long long &d = dernier[expediteur];
        const bool applique = numero > d; // strictement supérieur
        if (applique) {
            d = numero;
            ++appliques;
        } else {
            ++jetes;
        }
        std::cout << i << ' ' << expediteur << ' ' << numero << ' '
                  << (applique ? "APPLIQUE" : "JETE") << '\n';
    }
    std::cout << "APPLIQUES " << appliques << '\n';
    std::cout << "JETES " << jetes << '\n';
    return 0;
}
