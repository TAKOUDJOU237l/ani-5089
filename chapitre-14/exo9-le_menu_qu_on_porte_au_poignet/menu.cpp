// Un menu porte au poignet : il est COMPOSE sur la pose de paume de la main gauche, il n'apparait que
// quand la paume est tournee vers le visage, et on le vise avec la pose de VISEE de la main droite.
//
// Les poses ont la meme convention que NkXrPose : un point p de l'entite devient  q * p + position  dans
// l'espace de base ; la composition  A * B  place B (exprimee dans A) dans l'espace de base de A.
// J'ai recopie cette arithmetique ici pour pouvoir la tester sans le moteur ; le moteur convertit les
// NkXrPose lues sur le simulateur en Pose (voir deux-yeux-echelle.cpp).
//
// Banc : clang++ -std=c++17 -Wall -Wextra menu.cpp -o menu && ./menu
#include <cmath>
#include <cstdio>

namespace menu {

struct V3 { float x = 0, y = 0, z = 0; };
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 Cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float Longueur(V3 v) { return std::sqrt(Dot(v, v)); }
inline V3 Norme(V3 v) {
    const float n = std::sqrt(Dot(v, v));
    return n > 1e-6f ? v * (1.f / n) : V3{};
}

struct Quat { float x = 0, y = 0, z = 0, w = 1; };
inline Quat operator*(Quat a, Quat b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
inline Quat Conjugue(Quat q) { return {-q.x, -q.y, -q.z, q.w}; }
inline V3 Tourner(Quat q, V3 v) {  // q * v
    const V3 u = {q.x, q.y, q.z};
    const V3 t = Cross(u, v) * 2.f;
    return v + t * q.w + Cross(u, t);
}
inline Quat AutourDe(V3 axe, float radians) {
    const V3 a = Norme(axe);
    const float s = std::sin(radians * 0.5f);
    return {a.x * s, a.y * s, a.z * s, std::cos(radians * 0.5f)};
}
// Plus court arc qui amene la direction `de` sur la direction `vers`.
inline Quat DeVers(V3 de, V3 vers) {
    const V3 a = Norme(de), b = Norme(vers);
    const float d = Dot(a, b);
    if (d > 0.99999f) return {};
    V3 axe = Cross(a, b);
    if (Dot(axe, axe) < 1e-10f) axe = V3{0.f, 1.f, 0.f};
    return AutourDe(axe, std::acos(d > 1.f ? 1.f : (d < -1.f ? -1.f : d)));
}

struct Pose {
    V3 position;
    Quat orientation;
    V3 Transformer(V3 p) const { return Tourner(orientation, p) + position; }
};
// Composition : le resultat place `autre` (exprimee dans cette pose) dans l'espace de base de cette pose.
inline Pose operator*(const Pose& a, const Pose& b) {
    return {a.Transformer(b.position), a.orientation * b.orientation};
}
inline Pose Inverse(const Pose& p) {
    const Quat c = Conjugue(p.orientation);
    return {Tourner(c, p.position * -1.f), c};
}

// ---- La regle d'apparition --------------------------------------------------------------------------
// Normale de la paume : l'axe +Z de la pose de paume. Dans le simulateur, la pose de paume a l'orientation de
// la tete ; la tete regarde -Z, donc +Z local est la face de la main qui regarde vers le visage. C'est une
// CONVENTION que je pose (et qui se verifie sur le banc) : elle n'est pas donnee par le kit.
inline V3 NormaleDePaume(const Pose& paume) { return Tourner(paume.orientation, V3{0.f, 0.f, 1.f}); }
inline V3 DirectionDuRegard(const Pose& tete) { return Tourner(tete.orientation, V3{0.f, 0.f, -1.f}); }

// Seuil du produit scalaire entre la normale de la paume et la direction qui va de la paume vers l'oeil
// (l'oppose du regard). 1 : la paume regarde pile le visage ; 0,6 : a 53 degres pres.
constexpr float kSeuil = 0.6f;
inline float ProduitScalaire(const Pose& paume, const Pose& tete) {
    return Dot(NormaleDePaume(paume), DirectionDuRegard(tete) * -1.f);
}
inline bool MenuVisible(const Pose& paume, const Pose& tete) { return ProduitScalaire(paume, tete) > kSeuil; }

// ---- La composition : le menu est attache a la paume -------------------------------------------------
// Decalage LOCAL : 4 cm au-dessus de la main (axe Y de la paume) et 10 cm devant elle, vers le visage (axe Z).
inline Pose DecalageDuMenu() { return {V3{0.f, 0.04f, 0.10f}, Quat{}}; }
inline Pose PoseDuMenu(const Pose& paume) { return paume * DecalageDuMenu(); }

// Trois boutons empiles dans le repere du MENU (pas dans celui du monde) : ils suivent donc la main.
constexpr int kNbBoutons = 3;
constexpr float kLargeurBouton = 0.16f, kHauteurBouton = 0.07f, kPas = 0.08f, kMargeVisee = 0.01f;
inline const char* NomBouton(int i) {
    static const char* const noms[kNbBoutons] = {"REPRENDRE", "SCORE", "QUITTER"};
    return (i >= 0 && i < kNbBoutons) ? noms[i] : "";
}
inline V3 CentreLocalDuBouton(int i) { return V3{0.f, (1 - i) * kPas, 0.f}; }
inline V3 CentreDuBouton(const Pose& menu, int i) { return menu.Transformer(CentreLocalDuBouton(i)); }

// ---- Le pointage : un rayon issu de la pose de VISEE de la main droite --------------------------------
// Le rayon part de la position de la pose de visee et suit son axe -Z. On le passe dans le repere du menu
// (avec l'inverse de la pose du menu), on le coupe avec le plan z = 0, et on regarde quel bouton est touche.
struct Pointage {
    int bouton = -1;
    V3 impact;  // dans le repere du monde (pour dessiner l'extremite du rayon)
    bool plan = false;
};
inline Pointage Viser(const Pose& visee, const Pose& menu) {
    Pointage r;
    const Pose inv = Inverse(menu);
    const V3 o = inv.Transformer(visee.position);
    const V3 d = Tourner(inv.orientation, Tourner(visee.orientation, V3{0.f, 0.f, -1.f}));
    if (std::fabs(d.z) < 1e-6f) return r;
    const float t = -o.z / d.z;
    if (t <= 0.f) return r;
    const V3 local = o + d * t;
    r.plan = true;
    r.impact = menu.Transformer(local);
    for (int i = 0; i < kNbBoutons; ++i) {
        const V3 c = CentreLocalDuBouton(i);
        if (std::fabs(local.x - c.x) <= kLargeurBouton * 0.5f + kMargeVisee &&
            std::fabs(local.y - c.y) <= kHauteurBouton * 0.5f + kMargeVisee) {
            r.bouton = i;
            break;
        }
    }
    return r;
}

}  // namespace menu

#ifndef MENU_SANS_BANC
int main() {
    using namespace menu;
    const float pi = 3.14159265f;
    // Les poses MESUREES sur le simulateur NKXR (tete droite : yaw 0, pitch 0), espace STAGE :
    const Pose tete = {{0.f, 1.7f, 0.f}, Quat{}};
    const Pose paume = {{-0.18f, 1.40f, -0.25f}, Quat{}};
    const Pose visee = {{0.18f, 1.45f, -0.40f}, Quat{}};

    std::printf("-- apparition --\n");
    const Pose poignetOuvert = paume * Pose{{0, 0, 0}, AutourDe({1, 0, 0}, 0.f)};
    const Pose poignetBaisse = paume * Pose{{0, 0, 0}, AutourDe({1, 0, 0}, pi / 2)};
    std::printf("poignet tourne : dot = %.3f, seuil %.2f -> menu %s\n", (double)ProduitScalaire(poignetOuvert, tete),
                (double)kSeuil, MenuVisible(poignetOuvert, tete) ? "VISIBLE" : "cache");
    std::printf("poignet baisse : dot = %.3f, seuil %.2f -> menu %s\n", (double)ProduitScalaire(poignetBaisse, tete),
                (double)kSeuil, MenuVisible(poignetBaisse, tete) ? "VISIBLE" : "cache");

    std::printf("-- composition : le menu suit la main --\n");
    const Pose menuA = PoseDuMenu(poignetOuvert);
    const Pose menuB = PoseDuMenu(paume * Pose{{0, 0, 0}, AutourDe({0, 1, 0}, pi / 2)});  // main tournee de 90 degres
    const V3 nA = Tourner(menuA.orientation, V3{0, 0, 1}), nB = Tourner(menuB.orientation, V3{0, 0, 1});
    std::printf("menu main droite devant : centre (%.3f, %.3f, %.3f), normale (%.2f, %.2f, %.2f)\n",
                (double)menuA.position.x, (double)menuA.position.y, (double)menuA.position.z, (double)nA.x, (double)nA.y,
                (double)nA.z);
    std::printf("menu main tournee 90    : centre (%.3f, %.3f, %.3f), normale (%.2f, %.2f, %.2f)\n",
                (double)menuB.position.x, (double)menuB.position.y, (double)menuB.position.z, (double)nB.x, (double)nB.y,
                (double)nB.z);
    const float distA = Longueur(menuA.position - paume.position), distB = Longueur(menuB.position - paume.position);
    std::printf("distance menu-paume : %.3f puis %.3f (inchangee : le menu est attache a la paume)\n", (double)distA,
                (double)distB);

    std::printf("-- pointage --\n");
    const V3 cible = CentreDuBouton(menuA, 1);
    const Pose viseeVersScore = {visee.position, DeVers(V3{0, 0, -1}, cible - visee.position)};
    const Pointage p = Viser(viseeVersScore, menuA);
    std::printf("visee droite orientee vers SCORE -> bouton %d (%s), impact (%.3f, %.3f, %.3f)\n", p.bouton,
                NomBouton(p.bouton), (double)p.impact.x, (double)p.impact.y, (double)p.impact.z);
    const Pointage q = Viser(visee, menuA);  // la visee telle que le simulateur la donne : tout droit devant
    std::printf("visee droite telle que lue (tout droit) -> bouton %d\n", q.bouton);
    return 0;
}
#endif