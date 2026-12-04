// Exo 10 : la boucle des deux yeux autour de ce qui depend de l'oeil.
//
// Banc logiciel : la scene est un ensemble de points qui avancent, le "rendu" d'un
// oeil remplit un tampon de pixels. Les temps sont mesures avec steady_clock sur
// cette machine. La colonne gpu est le temps du remplissage des deux yeux (stand-in
// logiciel du temps carte) ; la colonne cpu est le temps des mises a jour de la scene.
// Ce ne sont pas des temps d'un casque. Pas de temps simule fixe : 72 Hz = 13888 us.
//
// Compilation : clang++ -std=c++17 -O1 -Wall trame.cpp -o trame
// Usage       : ./trame avant avant.txt      (version fautive)
//               ./trame apres apres.txt      (version corrigee)
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

static const int NK_XR_EYE_COUNT = 2;
static const long long kPasUs = 13888;       // un pas de temps a 72 Hz
static const long long kVitesse = 1000;      // milliemes d'unite par seconde
static const int kLargeur = 640, kHauteur = 720;

struct Scene {
    long long positionMicro = 0;  // position * 1e6, pour ne rien perdre
    int miseAJour = 0;            // compteur de mises a jour pendant la trame
    std::vector<float> points = std::vector<float>(20000, 1.0f);
};

static volatile float sinkF = 0;
static long long gTempsMajUs = 0;     // temps cumule des mises a jour pendant la trame
static long long gTempsRendusUs = 0;  // temps cumule des remplissages d'oeil pendant la trame
using Horloge = std::chrono::steady_clock;
static long long depuis(Horloge::time_point a) {
    return std::chrono::duration_cast<std::chrono::microseconds>(Horloge::now() - a).count();
}
static std::vector<uint8_t> tampon(kLargeur * kHauteur);

static void MettreAJourLaScene(Scene& s, long long dtUs) {
    const auto t0 = Horloge::now();
    s.positionMicro += kVitesse * dtUs;
    for (float& p : s.points) p = p * 1.0000001f + 0.0000001f;
    sinkF = s.points[0];
    ++s.miseAJour;
    gTempsMajUs += depuis(t0);
}

static void RendreOeil(const Scene& s, int oeil) {
    const auto t0 = Horloge::now();
    const uint8_t base = static_cast<uint8_t>((s.positionMicro / 1000000 + oeil) & 0xFF);
    for (int y = 0; y < kHauteur; ++y)
        for (int x = 0; x < kLargeur; ++x)
            tampon[static_cast<size_t>(y * kLargeur + x)] = static_cast<uint8_t>(base + x * 3 + y);
    gTempsRendusUs += depuis(t0);
}

/* ---- VERSION FAUTIVE (en commentaire) : la boucle des yeux autour de tout ----
void Trame(Scene& scene, long long dt) {
    for (int e = 0; e < NK_XR_EYE_COUNT; ++e) {
        MettreAJourLaScene(scene, dt);   // faux : la scene avance deux fois
        RendreOeil(scene, e);
    }
}
------------------------------------------------------------------------------ */

// Version corrigee : seul le rendu depend de l'oeil.
static void TrameCorrigee(Scene& scene, long long dt) {
    MettreAJourLaScene(scene, dt);           // une fois
    for (int e = 0; e < NK_XR_EYE_COUNT; ++e) {
        RendreOeil(scene, e);                // deux fois, et c'est tout
    }
}

// Copie executable de la version fautive ci-dessus, utilisee seulement pour le releve "avant".
static void TrameFautiveExecutable(Scene& scene, long long dt) {
    for (int e = 0; e < NK_XR_EYE_COUNT; ++e) {
        MettreAJourLaScene(scene, dt);
        RendreOeil(scene, e);
    }
}

int main(int argc, char** argv) {
    if (argc < 3) { std::cerr << "usage: trame avant|apres fichier\n"; return 1; }
    const bool avant = std::string(argv[1]) == "avant";
    std::ofstream out(argv[2]);
    Scene scene;
    for (int i = 0; i < 5; ++i) { Scene chaud; MettreAJourLaScene(chaud, kPasUs); RendreOeil(chaud, 0); }  // echauffement
    for (int trame = 1; trame <= 20; ++trame) {
        scene.miseAJour = 0;
        gTempsMajUs = 0;
        gTempsRendusUs = 0;
        if (avant) TrameFautiveExecutable(scene, kPasUs); else TrameCorrigee(scene, kPasUs);
        const long long gpu = gTempsRendusUs;  // remplissage des deux yeux
        const long long cpu = gTempsMajUs;     // mise a jour de la scene
        out << "trame : " << trame << ", gpu : " << gpu << ", cpu : " << cpu
            << ", scene : " << scene.miseAJour << ", position : " << scene.positionMicro / 1000000 << "\n";
    }
    std::cout << (avant ? "avant" : "apres") << " ecrit dans " << argv[2] << "\n";
    return 0;
}
