// Exo 10 : la boucle des deux yeux autour de ce qui depend de l'oeil.
//
// Banc logiciel : la scene est un ensemble de points qui avancent, le "rendu" d'un
// oeil remplit un tampon de pixels. Les temps sont mesures avec steady_clock sur
// cette machine. La colonne gpu est le temps du remplissage des deux yeux (stand-in
// logiciel du temps carte) ; la colonne cpu est le temps des mises a jour de la scene.
// Ce ne sont pas des temps d'un casque. Pas de temps simule fixe : 72 Hz = 13888 us.
//
// Compilation : clang++ -std=c++17 -O1 -Wall trame.cpp -o trame
// Usage       : ./trame avant avant.txt      (version fautive, ecrit aussi avant.png)
//               ./trame apres apres.txt      (version corrigee, ecrit aussi apres.png)
// Les PNG montrent la piste : un trait par trame, et l'objet (carre rouge) a la derniere trame.
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <cstdio>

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


// ---- Ecriture d'un PNG sans bibliotheque (deflate "stocke", sans compression) ----
static uint32_t crc32Octets(const uint8_t* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    for (size_t i = 0; i < n; ++i) {
        crc ^= d[i];
        for (int k = 0; k < 8; ++k) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return crc;
}
static void ecrireBloc(std::ofstream& f, const char type[5], const std::vector<uint8_t>& data) {
    uint8_t len[4] = {uint8_t(data.size() >> 24), uint8_t(data.size() >> 16), uint8_t(data.size() >> 8), uint8_t(data.size())};
    f.write(reinterpret_cast<const char*>(len), 4);
    std::vector<uint8_t> t(type, type + 4);
    t.insert(t.end(), data.begin(), data.end());
    f.write(reinterpret_cast<const char*>(t.data()), static_cast<std::streamsize>(t.size()));
    const uint32_t c = ~crc32Octets(t.data(), t.size());
    uint8_t cc[4] = {uint8_t(c >> 24), uint8_t(c >> 16), uint8_t(c >> 8), uint8_t(c)};
    f.write(reinterpret_cast<const char*>(cc), 4);
}
static void ecrirePng(const char* nom, int w, int h, const std::vector<uint8_t>& rgb) {
    std::vector<uint8_t> brut;
    for (int y = 0; y < h; ++y) {
        brut.push_back(0);
        brut.insert(brut.end(), rgb.begin() + y * w * 3, rgb.begin() + (y + 1) * w * 3);
    }
    std::vector<uint8_t> z = {0x78, 0x01};
    size_t pos = 0;
    while (pos < brut.size()) {
        const size_t n = std::min<size_t>(65535, brut.size() - pos);
        const bool dernier = pos + n >= brut.size();
        z.push_back(dernier ? 1 : 0);
        z.push_back(uint8_t(n)); z.push_back(uint8_t(n >> 8));
        z.push_back(uint8_t(~n)); z.push_back(uint8_t((~n) >> 8));
        z.insert(z.end(), brut.begin() + pos, brut.begin() + pos + n);
        pos += n;
    }
    uint32_t a = 1, b = 0;
    for (uint8_t v : brut) { a = (a + v) % 65521u; b = (b + a) % 65521u; }
    const uint32_t ad = (b << 16) | a;
    z.push_back(uint8_t(ad >> 24)); z.push_back(uint8_t(ad >> 16)); z.push_back(uint8_t(ad >> 8)); z.push_back(uint8_t(ad));
    std::ofstream f(nom, std::ios::binary);
    const uint8_t sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    f.write(reinterpret_cast<const char*>(sig), 8);
    std::vector<uint8_t> ihdr = {uint8_t(w >> 24), uint8_t(w >> 16), uint8_t(w >> 8), uint8_t(w),
                                 uint8_t(h >> 24), uint8_t(h >> 16), uint8_t(h >> 8), uint8_t(h), 8, 2, 0, 0, 0};
    ecrireBloc(f, "IHDR", ihdr);
    ecrireBloc(f, "IDAT", z);
    ecrireBloc(f, "IEND", {});
}

// Image de la piste : un trait par trame (position de l'objet), un carre a la derniere position.
// Dessinee a partir des positions mesurees du releve. 1 pixel = 1 millieme d'unite.
static void dessinerPiste(const char* nom, const std::vector<long long>& positions) {
    const int W = 640, H = 120;
    std::vector<uint8_t> img(static_cast<size_t>(W * H * 3), 255);
    auto point = [&](int x, int y, uint8_t r, uint8_t g, uint8_t b) {
        if (x < 0 || y < 0 || x >= W || y >= H) return;
        uint8_t* p = &img[static_cast<size_t>((y * W + x) * 3)];
        p[0] = r; p[1] = g; p[2] = b;
    };
    for (int x = 20; x < W - 20; ++x) point(x, 90, 150, 150, 150);          // la piste
    for (long long p : positions)                                            // un trait par trame
        for (int y = 70; y < 90; ++y) for (int e = 0; e < 2; ++e) point(static_cast<int>(20 + p) + e, y, 0, 0, 0);
    const int xf = static_cast<int>(20 + positions.back());                 // l'objet, a la derniere trame
    for (int y = 40; y < 64; ++y) for (int x = xf - 12; x < xf + 12; ++x) point(x, y, 200, 40, 40);
    ecrirePng(nom, W, H, img);
}

int main(int argc, char** argv) {
    if (argc < 3) { std::cerr << "usage: trame avant|apres fichier\n"; return 1; }
    const bool avant = std::string(argv[1]) == "avant";
    std::ofstream out(argv[2]);
    Scene scene;
    std::vector<long long> positions;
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
        positions.push_back(scene.positionMicro / 1000000);
    }
    dessinerPiste(avant ? "avant.png" : "apres.png", positions);
    std::cout << (avant ? "avant" : "apres") << " ecrit dans " << argv[2] << "\n";
    return 0;
}