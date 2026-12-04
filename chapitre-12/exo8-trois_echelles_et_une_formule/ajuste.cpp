// Outil d'exo 8 : lit mesures.txt (tes trois mesures), ajuste une droite
//   gpu = fixe + pente * (millions de pixels par oeil)
// par moindres carres, et ecrit formule.txt avec les deux paragraphes demandes.
// Il ne fabrique AUCUNE mesure : il calcule a partir de celles que tu as relevees.
//
// Compilation : clang++ -std=c++17 -Wall ajuste.cpp -o ajuste
// Usage       : ./ajuste largeurRecommandee hauteurRecommandee
//               (la taille par oeil donnee par ton systeme a l'echelle 1,00)
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

struct Mesure { long long echelle, pixels, gpu, cpu, cadence; };

int main(int argc, char** argv) {
    if (argc < 3) { std::cerr << "usage: ajuste largeur hauteur\n"; return 1; }
    const long long W = std::stoll(argv[1]);
    const long long H = std::stoll(argv[2]);
    std::ifstream in("mesures.txt");
    std::vector<Mesure> m;
    std::string ligne;
    while (std::getline(in, ligne)) {
        Mesure x{};
        if (std::sscanf(ligne.c_str(),
                        "echelle : %lld, pixels : %lld, gpu : %lld, cpu : %lld, cadence : %lld",
                        &x.echelle, &x.pixels, &x.gpu, &x.cpu, &x.cadence) == 5) m.push_back(x);
    }
    if (m.size() < 3) { std::cerr << "il faut au moins trois lignes valides\n"; return 1; }

    double sx = 0, sy = 0, sxx = 0, sxy = 0;
    const double n = static_cast<double>(m.size());
    for (const Mesure& x : m) {
        const double mp = static_cast<double>(x.pixels) / 1e6;
        sx += mp; sy += static_cast<double>(x.gpu); sxx += mp * mp; sxy += mp * x.gpu;
    }
    const double pente = (n * sxy - sx * sy) / (n * sxx - sx * sx);
    const double fixe = (sy - pente * sx) / n;

    bool cadenceStable = true;
    for (const Mesure& x : m) if (x.cadence != m[0].cadence) cadenceStable = false;

    const long long w60 = W * 600 / 1000, h60 = H * 600 / 1000;
    const long long px60 = w60 * h60;
    const double gpu60 = fixe + pente * static_cast<double>(px60) / 1e6;

    std::ofstream out("formule.txt");
    out << "Ma formule : temps GPU en microsecondes = " << std::lround(fixe) << " + "
        << std::lround(pente) << " x (millions de pixels par oeil). Les deux nombres viennent d'une droite "
        << "ajustee par moindres carres sur mes " << m.size() << " mesures (echelles";
    for (const Mesure& x : m) out << " " << x.echelle;
    out << "). Le premier nombre, " << std::lround(fixe)
        << ", est le cout fixe : il ne se gagne pas en baissant la resolution. Le second, "
        << std::lround(pente) << ", est le cout par million de pixels et par oeil.\n\n";
    out << "Ce qu'elle predit a 0,60 : a l'echelle 0,60 la taille par oeil est " << w60 << " sur "
        << h60 << ", soit " << px60 << " pixels. Le temps GPU predit vaut "
        << std::lround(fixe) << " + " << std::lround(pente) << " x " << px60 << " / 1000000 = "
        << std::lround(gpu60) << " microsecondes. C'est un calcul, pas une mesure : je ne l'ai pas encore "
        << "verifie par une quatrieme execution.\n";
    out.close();

    std::cout << "fixe=" << fixe << " pente=" << pente << " gpu(0,60)=" << gpu60 << "\n";
    if (!cadenceStable) std::cout << "ATTENTION : la cadence change entre les mesures, la formule est douteuse.\n";
    return 0;
}
