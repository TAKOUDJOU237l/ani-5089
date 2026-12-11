#include <iostream>
#include <string>

// Plus grand entier r tel que r * r <= v, sans virgule.
static long long racineEntiere(long long v) {
    if (v <= 0) return 0;
    long long r = 0;
    long long bas = 0, haut = 4000000000LL;
    while (bas < haut) {
        const long long milieu = bas + (haut - bas + 1) / 2;
        if (milieu * milieu <= v) bas = milieu; else haut = milieu - 1;
    }
    r = bas;
    return r;
}

int main() {
    int n = 0;
    if (!(std::cin >> n)) n = 0;
    int verticaux = 0, utilisables = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long x = 0, y = 0, z = 0;
        if (!(std::cin >> nom >> x >> y >> z)) break;
        (void)y;  // aplatissement : la composante verticale est mise a zero
        const long long longueur = racineEntiere(x * x + z * z);
        if (longueur <= 100) {
            ++verticaux;
            std::cout << nom << " REGARD VERTICAL\n";
            continue;
        }
        ++utilisables;
        const long long ax = x * 1000 / longueur;  // la division entiere tronque vers zero
        const long long az = z * 1000 / longueur;
        const long long dx = -az;
        const long long dz = ax;
        std::cout << nom << ' ' << ax << ' ' << az << ' ' << dx << ' ' << dz << '\n';
    }
    std::cout << "VERTICAUX " << verticaux << '\n';
    std::cout << "UTILISABLES " << utilisables << '\n';
    return 0;
}
