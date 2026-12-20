// Le banc du son : une source immobile, une tete qui fait un tour complet, un mur qui s'interpose.
// Compile seul : clang++ -std=c++17 -Wall -Wextra auditeur.cpp -o auditeur
//   ./auditeur            ecrit panoramique.txt et occlusion.txt
//   ./auditeur --oubli    meme banc SANS poser l'orientation de l'auditeur : panoramique-oubli.txt
//
// IMPORTANT : ce banc n'emploie pas le mixeur de NKAudio. Les gains sont calcules ici, par ma propre
// loi (panoramique a puissance constante, attenuation en un sur d avec distance minimale de 1 m,
// passe-bas derriere la tete = -30 % de volume au maximum). Ils different donc de l'exemple de l'enonce.
#include <cmath>
#include <cstdio>
#include <cstring>

struct Vec3 {
    float x, y, z;
};
inline Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator*(Vec3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float Dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 Cross(Vec3 a, Vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline float Longueur(Vec3 a) { return std::sqrt(Dot(a, a)); }

// Ce que le suivi de la tete donne a chaque image.
struct PoseTete {
    Vec3 position;
    Vec3 avant;
    Vec3 haut;
};

// Le "pilote" audio : ce qu'on lui pose a chaque image est tout ce qu'il connait de l'auditeur.
struct PiloteAudio {
    Vec3 position = {0.f, 0.f, 0.f};
    Vec3 avant = {0.f, 0.f, -1.f};  // valeur de depart : regard vers -Z
    Vec3 haut = {0.f, 1.f, 0.f};
    void PoserPosition(Vec3 p) { position = p; }
    void PoserOrientation(Vec3 a, Vec3 h) {
        avant = a;
        haut = h;
    }
};

// A CHAQUE IMAGE : la position, puis l'orientation avec l'avant ET le haut.
// Le decalage de monde (chapitre 17) est ajoute a la position : l'auditeur est dans le monde, comme les mains.
void MettreAJourLAuditeur(PiloteAudio& audio, const PoseTete& lue, Vec3 decalageDeMonde, bool oublierOrientation) {
    audio.PoserPosition(lue.position + decalageDeMonde);
    if (!oublierOrientation) audio.PoserOrientation(lue.avant, lue.haut);
}

// Pose de la tete pour un lacet (degres, positif = vers la gauche) : avant = (-sin, 0, -cos), haut = +Y.
PoseTete PoseDuLacet(float lacetDegres) {
    const float r = lacetDegres * 3.14159265f / 180.f;
    return {{0.f, 0.f, 0.f}, {-std::sin(r), 0.f, -std::cos(r)}, {0.f, 1.f, 0.f}};
}

struct Gains {
    long long gauche;  // milliemes
    long long droite;
};

Gains CalculerLesGains(const PiloteAudio& audio, Vec3 source) {
    const Vec3 vers = source - audio.position;
    float distance = Longueur(vers);
    if (distance < 1e-4f) return {0, 0};
    const Vec3 dir = vers * (1.f / distance);
    Vec3 droite = Cross(audio.avant, audio.haut);  // c'est pour cela qu'il faut le haut
    droite = droite * (1.f / Longueur(droite));
    const float p = Dot(droite, dir);              // -1 : tout a gauche, +1 : tout a droite
    const float devant = Dot(audio.avant, dir);    // +1 : devant, -1 : derriere
    const float theta = (p + 1.f) * 3.14159265f / 4.f;
    const float gG = std::cos(theta), gD = std::sin(theta);   // puissance constante
    const float minimale = 1.0f;                               // metres : plancher de l'attenuation
    const float dist = distance > minimale ? distance : minimale;
    const float att = minimale / dist;                         // un sur d
    const float derriere = devant < 0.f ? -devant : 0.f;
    const float passeBas = 1.f - 0.3f * derriere;              // le passe-bas retire du volume derriere
    return {(long long)(1000.f * gG * att * passeBas), (long long)(1000.f * gD * att * passeBas)};
}

// --- occlusion a trois rayons, en 2D (x, z), longueurs en millimetres ---
struct P2 {
    float x, z;
};
static float Orient(P2 a, P2 b, P2 c) { return (b.x - a.x) * (c.z - a.z) - (b.z - a.z) * (c.x - a.x); }
static bool SegmentsSeCroisent(P2 a, P2 b, P2 c, P2 d) {
    const float o1 = Orient(a, b, c), o2 = Orient(a, b, d), o3 = Orient(c, d, a), o4 = Orient(c, d, b);
    return ((o1 > 0) != (o2 > 0)) && ((o3 > 0) != (o4 > 0));
}

// Le mur est en x = 750, avec une porte ouverte de 380 mm de large (z entre -190 et +190).
static bool RayonBloque(P2 source, P2 cible) {
    const P2 murGauche1 = {750.f, -3000.f}, murGauche2 = {750.f, -190.f};
    const P2 murDroit1 = {750.f, 190.f}, murDroit2 = {750.f, 3000.f};
    return SegmentsSeCroisent(source, cible, murGauche1, murGauche2) ||
           SegmentsSeCroisent(source, cible, murDroit1, murDroit2);
}

int main(int argc, char** argv) {
    const bool oubli = (argc > 1 && std::strcmp(argv[1], "--oubli") == 0);
    const Vec3 source = {1.5f, 0.f, 0.f};  // immobile, a 1,50 m sur la droite

    // 1) le panoramique : huit lacets, de 0 a 315 par pas de 45
    FILE* f = std::fopen(oubli ? "panoramique-oubli.txt" : "panoramique.txt", "w");
    if (!f) return 1;
    PiloteAudio audio;
    for (int lacet = 0; lacet < 360; lacet += 45) {
        MettreAJourLAuditeur(audio, PoseDuLacet((float)lacet), {0.f, 0.f, 0.f}, oubli);
        const Gains g = CalculerLesGains(audio, source);
        std::fprintf(f, "lacet : %d, gauche : %lld, droite : %lld\n", lacet, g.gauche, g.droite);
        std::printf("lacet : %d, gauche : %lld, droite : %lld\n", lacet, g.gauche, g.droite);
    }
    std::fclose(f);

    if (oubli) return 0;

    // controle du decalage de monde : meme tete, mais le monde a ete decale de 0,5 m vers la source
    {
        PiloteAudio a2;
        MettreAJourLAuditeur(a2, PoseDuLacet(0.f), {0.5f, 0.f, 0.f}, false);
        const Gains g = CalculerLesGains(a2, source);
        std::printf("controle : avec un decalage de monde de 0,5 m vers la source, gauche %lld, droite %lld "
                    "(position de l'auditeur x = %.1f m)\n", g.gauche, g.droite, (double)a2.position.x);
    }

    // 2) l'occlusion : l'auditeur longe le mur, six positions ; trois rayons vers le centre et vers deux
    //    points a 300 mm de part et d'autre
    FILE* o = std::fopen("occlusion.txt", "w");
    if (!o) return 1;
    const P2 src = {1500.f, 0.f};
    const float positionsZ[6] = {0.f, 200.f, 400.f, 600.f, 800.f, 1000.f};
    const float decalages[3] = {-300.f, 0.f, 300.f};
    for (int i = 0; i < 6; ++i) {
        int bloques = 0;
        for (float d : decalages)
            if (RayonBloque(src, {0.f, positionsZ[i] + d})) ++bloques;
        const long long occlusion = bloques * 1000 / 3;
        const long long volume = 1000 * (1000 - occlusion) / 1000;
        std::fprintf(o, "position : %d, bloques : %d, occlusion : %lld, volume : %lld\n", i + 1, bloques, occlusion,
                     volume);
        std::printf("position : %d, bloques : %d, occlusion : %lld, volume : %lld\n", i + 1, bloques, occlusion,
                    volume);
    }
    std::fclose(o);
    return 0;
}
