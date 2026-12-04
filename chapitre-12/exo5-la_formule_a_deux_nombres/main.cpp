#include <iostream>
#include <string>

// Temps GPU predit = fixe + pente * pixels / 1000000 (multiplication d'abord).
static long long pixelsPourEchelle(long long largeur, long long hauteur, long long echelle) {
    const long long w = largeur * echelle / 1000;  // chaque dimension tronquee seule
    const long long h = hauteur * echelle / 1000;
    return w * h;
}

static long long tempsPredit(long long fixe, long long pente, long long pixels) {
    return fixe + pente * pixels / 1000000;
}

int main() {
    long long fixe = 0, pente = 0, budget = 0;
    int n = 0;
    std::cin >> fixe >> pente >> budget >> n;
    int tiennent = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long largeur = 0, hauteur = 0, echelle = 0;
        std::cin >> nom >> largeur >> hauteur >> echelle;
        const long long pixels = pixelsPourEchelle(largeur, hauteur, echelle);
        const long long temps = tempsPredit(fixe, pente, pixels);
        const bool tient = temps <= budget;
        if (tient) ++tiennent;
        std::string meilleure = "AUCUNE";
        for (long long e = 2000; e >= 200; e -= 5) {
            if (tempsPredit(fixe, pente, pixelsPourEchelle(largeur, hauteur, e)) <= budget) {
                meilleure = std::to_string(e);
                break;
            }
        }
        std::cout << nom << " " << pixels << " " << temps << " "
                  << (tient ? "TIENT" : "DEPASSE") << " " << meilleure << "\n";
    }
    std::cout << "TIENNENT " << tiennent << "\n";
    return 0;
}
