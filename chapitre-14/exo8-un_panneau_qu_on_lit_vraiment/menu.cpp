// Un menu pose dans la paume de la main gauche : il apparait quand la paume regarde la tete,
// on le vise avec le rayon de la main droite.
// Banc : clang++ -std=c++17 -Wall -Wextra menu.cpp -o menu && ./menu
// Dans le moteur : deux-yeux-echelle.cpp inclut ce fichier (MASALLE_MENU=1 ou 2).
#include <cmath>
#include <cstdio>

namespace menu {

struct V3 { float x, y, z; };
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 Norme(V3 v) {
    const float n = std::sqrt(Dot(v, v));
    return n > 1e-6f ? v * (1.f / n) : V3{0.f, 0.f, 0.f};
}

// Le seuil : dot(normale de la paume, direction paume -> tete). 1 = la paume regarde la tete.
// 0,6 = environ 53 degres d'ecart au plus. Plus bas, le menu surgit quand on bouge la main
// sans y penser ; plus haut, il faut presenter la paume trop parfaitement.
constexpr float kSeuil = 0.6f;

// Les boutons : grands. Une cible de 0,16 m x 0,07 m a 0,5 m de l'oeil mesure plus de 10 degres
// de large : on ne la rate pas. Une marge de visee de 1 cm les agrandit encore pour la selection.
constexpr float kLargeurBouton = 0.16f, kHauteurBouton = 0.07f, kPas = 0.08f, kMargeVisee = 0.01f;
constexpr int kNbBoutons = 3;
inline const char* NomBouton(int i) {
    static const char* const noms[kNbBoutons] = {"REPRENDRE", "SCORE", "QUITTER"};
    return (i >= 0 && i < kNbBoutons) ? noms[i] : "";
}

// Le menu apparait si la paume regarde la tete.
inline bool MenuVisible(V3 normalePaume, V3 posPaume, V3 posTete) {
    return Dot(Norme(normalePaume), Norme(posTete - posPaume)) > kSeuil;
}

// Centre du bouton i : a 10 cm au-dessus de la paume (le long de sa normale), les boutons empiles.
inline V3 CentreBouton(V3 posPaume, V3 normalePaume, int i) {
    const V3 base = posPaume + Norme(normalePaume) * 0.10f + V3{0.f, 0.03f, 0.f};
    return base + V3{0.f, (1 - i) * kPas, 0.f};
}

// Le rayon part de la POSE DE VISEE de la main droite (pas de la pose de prise).
// Le menu est un plan vertical de normale `normalePaume` (approximee ici par l'axe Z).
// Renvoie l'indice du bouton touche, ou -1.
inline int BoutonVise(V3 origine, V3 directionVisee, V3 posPaume, V3 normalePaume, V3* impact = nullptr) {
    const V3 n = Norme(normalePaume);
    const V3 centre = CentreBouton(posPaume, normalePaume, 1);
    const float den = Dot(Norme(directionVisee), n);
    if (std::fabs(den) < 1e-5f) return -1;
    const float t = Dot(centre - origine, n) / den;
    if (t <= 0.f) return -1;
    const V3 p = origine + Norme(directionVisee) * t;
    if (impact) *impact = p;
    for (int i = 0; i < kNbBoutons; ++i) {
        const V3 c = CentreBouton(posPaume, normalePaume, i);
        if (std::fabs(p.x - c.x) <= kLargeurBouton * 0.5f + kMargeVisee &&
            std::fabs(p.y - c.y) <= kHauteurBouton * 0.5f + kMargeVisee)
            return i;
    }
    return -1;
}

}  // namespace menu

#ifndef MENU_SANS_BANC
int main() {
    using namespace menu;
    const V3 tete = {0.f, 1.7f, 0.f};
    const V3 paume = {-0.15f, 1.35f, -0.5f};
    const V3 normaleOuverte = {0.f, 0.3f, 1.f};   // la paume se tourne vers le visage
    const V3 normaleRangee = {-1.f, 0.f, 0.f};    // la main est tournee vers l'exterieur
    const float dO = Dot(Norme(normaleOuverte), Norme(tete - paume));
    const float dR = Dot(Norme(normaleRangee), Norme(tete - paume));
    std::printf("paume ouverte : dot = %.3f, seuil %.2f -> menu %s\n", (double)dO, (double)kSeuil,
                MenuVisible(normaleOuverte, paume, tete) ? "VISIBLE" : "cache");
    std::printf("main rangee   : dot = %.3f, seuil %.2f -> menu %s\n", (double)dR, (double)kSeuil,
                MenuVisible(normaleRangee, paume, tete) ? "VISIBLE" : "cache");
    const V3 main2 = {0.10f, 1.30f, -0.30f};
    const V3 cible = CentreBouton(paume, normaleOuverte, 1) + V3{0.02f, 0.f, 0.f};
    const int b = BoutonVise(main2, cible - main2, paume, normaleOuverte);
    std::printf("rayon de la main droite -> bouton %d (%s)\n", b, NomBouton(b));
    if (b >= 0) std::printf("[haptique] main droite : impulsion 0,1 s, amplitude 0,3 (au survol)\n");
    const V3 loin = CentreBouton(paume, normaleOuverte, 1) + V3{0.30f, 0.f, 0.f};
    std::printf("rayon trop a droite -> bouton %d\n", BoutonVise(main2, loin - main2, paume, normaleOuverte));
    return 0;
}
#endif
