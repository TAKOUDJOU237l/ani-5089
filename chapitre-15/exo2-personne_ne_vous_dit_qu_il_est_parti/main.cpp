// Liste des hôtes visibles à partir de leurs balises : seul le silence dit qu'on est parti.
#include <iostream>
#include <string>
#include <vector>
#include <map>

int main() {
    long long peremption = 0;
    int h = 0;
    std::cin >> peremption >> h;
    std::vector<std::string> noms(h);
    std::map<std::string, long long> derniere; // seulement pour les hôtes qui ont émis
    std::map<std::string, bool> declare;
    for (int i = 0; i < h; ++i) {
        std::cin >> noms[i];
        declare[noms[i]] = true;
    }
    int b = 0;
    std::cin >> b;
    for (int i = 0; i < b; ++i) {
        long long instant = 0;
        std::string hote;
        std::cin >> instant >> hote;
        if (declare.count(hote)) derniere[hote] = instant; // hôte inconnu : ignoré ; on garde la dernière
    }
    long long maintenant = 0;
    std::cin >> maintenant;
    int visibles = 0, perdus = 0;
    for (const std::string &nom : noms) {
        auto it = derniere.find(nom);
        if (it == derniere.end()) {
            std::cout << nom << " JAMAIS VU\n";
            continue;
        }
        const long long age = maintenant - it->second;
        const bool visible = age <= peremption; // comparaison large
        std::cout << nom << ' ' << it->second << ' ' << age << ' ' << (visible ? "VISIBLE" : "PERDU") << '\n';
        if (visible) ++visibles; else ++perdus;
    }
    std::cout << "VISIBLES " << visibles << '\n';
    std::cout << "PERDUS " << perdus << '\n';
    return 0;
}
