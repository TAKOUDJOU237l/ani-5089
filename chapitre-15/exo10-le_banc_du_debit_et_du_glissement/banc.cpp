// Banc du debit et du glissement.
// - compte les octets du paquet REEL (structure envoyee, en-tete compris) ;
// - releve le debit de plusieurs configurations -> debit.txt ;
// - interpole entre deux positions recues, lineairement (position) et spheriquement
//   (orientation) -> interpolation.txt ;
// - extrapole avec la derniere vitesse connue, bornee a 100 ms.
// Compiler : clang++ -std=c++17 -Wall banc.cpp -o banc   puis   ./banc
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

struct Pose {            // une pose : position (3 flottants) + orientation (4 flottants)
    float position[3];
    float orientation[4];
};
struct Paquet {          // ce qui part vraiment sur le reseau
    std::uint32_t identifiant;
    std::uint32_t trame;
    Pose tete, mainGauche, mainDroite;
};
static_assert(sizeof(Pose) == 28, "une pose fait 28 octets");
static_assert(sizeof(Paquet) == 92, "une personne par envoi : 8 d'en-tete + 3 x 28");

constexpr double kBorneExtrapolationMs = 100.0; // chapitre 10 : au-dela, on s'arrete

// --- interpolation --------------------------------------------------------------
struct Quat { double w, x, y, z; };
static Quat Slerp(Quat a, Quat b, double t) {
    double d = a.w * b.w + a.x * b.x + a.y * b.y + a.z * b.z;
    if (d < 0) { b = { -b.w, -b.x, -b.y, -b.z }; d = -d; } // le chemin le plus court
    if (d > 0.9995) { // presque egaux : interpolation lineaire normalisee
        Quat r = { a.w + (b.w - a.w) * t, a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t };
        const double n = std::sqrt(r.w * r.w + r.x * r.x + r.y * r.y + r.z * r.z);
        return { r.w / n, r.x / n, r.y / n, r.z / n };
    }
    const double theta = std::acos(d), s = std::sin(theta);
    const double ka = std::sin((1 - t) * theta) / s, kb = std::sin(t * theta) / s;
    return { ka * a.w + kb * b.w, ka * a.x + kb * b.x, ka * a.y + kb * b.y, ka * a.z + kb * b.z };
}

// --- extrapolation bornee -------------------------------------------------------
// position affichee quand aucun paquet n'est arrive depuis msDepuisDernier.
static double Extrapole(double derniere, double vitesseParMs, double msDepuisDernier) {
    const double dt = msDepuisDernier < kBorneExtrapolationMs ? msDepuisDernier : kBorneExtrapolationMs;
    return derniere + vitesseParMs * dt;
}

int main() {
    // 1. debit
    const int octets = (int)sizeof(Paquet);
    struct Config { int personnes, cadence; };
    const Config configs[] = { { 2, 20 }, { 8, 20 }, { 16, 20 }, { 8, 72 }, { 16, 72 } };
    std::FILE *f = std::fopen("debit.txt", "w");
    if (!f) return 1;
    for (const Config &c : configs)
        std::fprintf(f, "personnes : %d, cadence : %d, octets : %d, debit : %d\n",
                     c.personnes, c.cadence, octets, octets * c.personnes * c.cadence);
    std::fclose(f);

    // 2. interpolation : positions recues (en milliemes), 4 images d'affichage entre deux paquets
    const std::vector<long long> recues = { 0, 1000, 1400, 1100 };
    const long long images = 4;
    f = std::fopen("interpolation.txt", "w");
    if (!f) return 1;
    long long numero = 0;
    for (std::size_t s = 0; s + 1 < recues.size(); ++s)
        for (long long i = 0; i < images; ++i)
            std::fprintf(f, "image : %lld, fraction : %lld, position : %lld\n", numero++,
                         i * 1000 / images, recues[s] + (recues[s + 1] - recues[s]) * i / images);
    std::fprintf(f, "image : %lld, fraction : 1000, position : %lld\n", numero, recues.back());
    std::fclose(f);

    // 3. ce que le banc affiche a l'ecran (et qui n'est pas dans les fichiers)
    std::printf("octets d'un paquet reel : %d\n", octets);
    const Quat a = { 1, 0, 0, 0 }, b = { std::cos(0.5), 0, std::sin(0.5), 0 }; // 0 puis 1 radian autour de y
    for (double t : { 0.0, 0.25, 0.5, 1.0 }) {
        const Quat q = Slerp(a, b, t);
        std::printf("slerp t=%.2f : w=%.4f y=%.4f (norme %.4f)\n", t, q.w, q.y,
                    std::sqrt(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z));
    }
    // deux paquets a 50 ms d'ecart : 0 puis 1000 -> vitesse 20 par ms
    for (double ms : { 0.0, 30.0, 100.0, 250.0, 1000.0 })
        std::printf("extrapolation %6.0f ms apres le dernier paquet : position %.0f\n", ms,
                    Extrapole(1000.0, (1000.0 - 0.0) / 50.0, ms));
    return 0;
}
