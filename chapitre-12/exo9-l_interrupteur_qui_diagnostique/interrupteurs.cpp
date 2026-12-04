// Interrupteurs d'execution pour les postes lourds : ombres, post-traitement
// (et occultation ambiante). Ils se coupent SANS recompiler :
//   - par variable d'environnement : NK_OMBRES=0, NK_POST=0, NK_AO=0
//   - par fichier interrupteurs.txt relu a chaque trame : lignes "ombres 0", "post 1", "ao 0"
// Le fichier l'emporte sur l'environnement. Absent => tout reste allume.
//
// Cette unite est a brancher dans la trame du moteur : chaque poste lourd est
// entoure de  if (sw.ombres) { ... }.  Le main ci-dessous est un banc minimal qui
// montre la coupure a l'execution (travail logiciel reel, chronometre) ; il ne
// remplace pas ta scene.
//
// Compilation : clang++ -std=c++17 -Wall interrupteurs.cpp -o interrupteurs
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

struct Interrupteurs {
    bool ombres = true;
    bool postTraitement = true;
    bool occultation = true;
};

static bool lireEnv(const char* nom, bool defaut) {
    const char* v = std::getenv(nom);
    if (v == nullptr) return defaut;
    return std::string(v) != "0";
}

// A appeler au debut de chaque trame : le changement est pris au vol.
Interrupteurs LireInterrupteurs() {
    Interrupteurs s;
    s.ombres = lireEnv("NK_OMBRES", true);
    s.postTraitement = lireEnv("NK_POST", true);
    s.occultation = lireEnv("NK_AO", true);
    std::ifstream f("interrupteurs.txt");
    std::string nom;
    int val = 1;
    while (f >> nom >> val) {
        if (nom == "ombres") s.ombres = val != 0;
        if (nom == "post") s.postTraitement = val != 0;
        if (nom == "ao") s.occultation = val != 0;
    }
    return s;
}

static volatile unsigned sink = 0;

static long long chronometrer(bool actif, int charge) {
    if (!actif) return 0;
    const auto t0 = std::chrono::steady_clock::now();
    unsigned acc = 1;
    for (int i = 0; i < charge; ++i) acc = acc * 1664525u + 1013904223u;
    sink = acc;
    const auto t1 = std::chrono::steady_clock::now();
    return std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count();
}

int main() {
    const Interrupteurs sw = LireInterrupteurs();
    std::cout << "ombres " << (sw.ombres ? "ON" : "OFF") << ", post " << (sw.postTraitement ? "ON" : "OFF")
              << ", ao " << (sw.occultation ? "ON" : "OFF") << "\n";
    std::cout << "cout ombres (us)       : " << chronometrer(sw.ombres, 4000000) << "\n";
    std::cout << "cout post-traitement   : " << chronometrer(sw.postTraitement, 8000000) << "\n";
    std::cout << "cout occultation       : " << chronometrer(sw.occultation, 12000000) << "\n";
    return 0;
}
