// Interrupteurs d'execution de la salle : les ombres et le post-traitement.
//
// Cette unite est UTILISEE par le programme qui a produit avec.png et sans.png :
// deux-yeux-echelle.cpp fait  #include "interrupteurs.cpp"  puis lit l'etat au demarrage.
//   - post-traitement coupe : cfgSalle.Disable(NK_SS_POST_PROCESS) avant la creation des renderers ;
//   - ombres allumees       : castShadow = true sur la lumiere et sur les objets dessines.
//
// Aucun interrupteur n'exige de recompiler : ils se lisent dans l'environnement
//   NK_POST=0    coupe tout le post-traitement (tonemap, bloom, FXAA, occultation ambiante)
//   NK_AO=0      coupe l'occultation ambiante SEULE (postProcess.ssao)
//   NK_BLOOM=0   coupe le bloom seul        (postProcess.bloom)
//   NK_FXAA=0    coupe le FXAA seul         (postProcess.fxaa)
//   NK_TONEMAP=0 coupe le tonemap seul      (postProcess.aces)
//   NK_OMBRES=1  allume les ombres (elles sont eteintes par defaut dans cette salle)
// ou dans un fichier interrupteurs.txt place a cote de l'executable, une ligne par interrupteur :
//   post 0
//   ao 0
//   ombres 1
// Le fichier l'emporte sur l'environnement. Le choix est lu une fois, au demarrage : le post-traitement
// est decide a la creation des renderers, il faut donc relancer le programme (sans le recompiler).
//
// Banc autonome (sans le moteur) : clang++ -std=c++17 -Wall -DINTERRUPTEURS_BANC interrupteurs.cpp -o interrupteurs
#ifndef INTERRUPTEURS_CPP
#define INTERRUPTEURS_CPP
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

struct Interrupteurs {
    bool ombres = false;          // eteintes dans cette salle au depart
    bool postTraitement = true;   // allume au depart
    bool occultation = true;      // SSAO, un effet du post-traitement
    bool bloom = true;
    bool fxaa = true;
    bool tonemap = true;
};

static inline bool LireInterrupteurEnv(const char* nom, bool defaut) {
    const char* v = std::getenv(nom);
    if (v == nullptr || v[0] == '\0') return defaut;
    return v[0] != '0';
}

static inline Interrupteurs LireInterrupteurs() {
    Interrupteurs s;
    s.postTraitement = LireInterrupteurEnv("NK_POST", s.postTraitement);
    s.ombres = LireInterrupteurEnv("NK_OMBRES", s.ombres);
    s.occultation = LireInterrupteurEnv("NK_AO", s.occultation);
    s.bloom = LireInterrupteurEnv("NK_BLOOM", s.bloom);
    s.fxaa = LireInterrupteurEnv("NK_FXAA", s.fxaa);
    s.tonemap = LireInterrupteurEnv("NK_TONEMAP", s.tonemap);
    std::ifstream f("interrupteurs.txt");
    std::string nom;
    int val = 1;
    while (f >> nom >> val) {
        if (nom == "post") s.postTraitement = val != 0;
        if (nom == "ombres") s.ombres = val != 0;
        if (nom == "ao") s.occultation = val != 0;
        if (nom == "bloom") s.bloom = val != 0;
        if (nom == "fxaa") s.fxaa = val != 0;
        if (nom == "tonemap") s.tonemap = val != 0;
    }
    return s;
}

#ifdef INTERRUPTEURS_BANC
int main() {
    const Interrupteurs sw = LireInterrupteurs();
    std::cout << "post-traitement " << (sw.postTraitement ? "ALLUME" : "COUPE") << "\n";
    std::cout << "ombres " << (sw.ombres ? "ALLUMEES" : "ETEINTES") << "\n";
    std::cout << "ao " << (sw.occultation ? "ALLUME" : "COUPE") << ", bloom " << (sw.bloom ? "ALLUME" : "COUPE")
              << ", fxaa " << (sw.fxaa ? "ALLUME" : "COUPE") << ", tonemap " << (sw.tonemap ? "ALLUME" : "COUPE") << "\n";
    return 0;
}
#endif

#endif
