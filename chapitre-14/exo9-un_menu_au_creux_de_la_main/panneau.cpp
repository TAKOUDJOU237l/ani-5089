// Un panneau de texte pose dans la salle, avec une hauteur de lettre CALCULEE (pas posee en dur).
// Le texte est dessine avec une police 5 x 7 faite de petits cubes, pour que la hauteur de lettre soit
// exactement celle qu'on calcule, en millimetres.
// Compile seul (banc) : clang++ -std=c++17 -Wall -Wextra panneau.cpp -o panneau && ./panneau
// Dans le moteur : deux-yeux-echelle.cpp inclut ce fichier (voir MASALLE_PANNEAU).
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace panneau {

struct CubeP {
    float cx, cy, cz;  // centre, en metres
    float sx, sy, sz;  // dimensions, en metres
    bool fond;         // vrai pour la plaque du fond, faux pour une lettre
};

// Combien de pixels le dispositif met dans un degre, au centre de l'image :
// la focale en pixels vaut (hauteur / 2) / tan(champ / 2).
inline double DensiteAngulaire(int hauteurPixels, double champVerticalDegres) {
    const double pi = 3.14159265358979;
    const double focale = (hauteurPixels * 0.5) / std::tan(champVerticalDegres * 0.5 * pi / 180.0);
    return focale * pi / 180.0;
}

// La regle du chapitre : une lettre lisible occupe environ un degre, soit distance / 57, quand le casque met
// 21 pixels par degre (le Quest 2). Avec une autre densite, on garde le meme nombre de pixels :
// hauteur = distance / 57 * 21 / densite.
inline double HauteurDeLettreMm(double distanceMm, double densite) {
    return distanceMm / 57.0 * 21.0 / densite;
}

// Hauteur d'une lettre a l'ecran, en pixels, a une distance donnee.
inline double PixelsDeLettre(double hauteurMm, double distanceMm, double densite) {
    const double pi = 3.14159265358979;
    return std::atan(hauteurMm / distanceMm) * 180.0 / pi * densite;
}

// Le texte du panneau : cent caracteres au plus.
inline std::string TexteDuPanneau() { return "ARMOIRE : BALLES, PIONS, QUEUES ET MANETTES. FERMER A CLE."; }
inline bool TexteAcceptable(const std::string& t) { return t.size() <= 100; }

// Police 5 x 7 : sept lignes de cinq colonnes.
inline const char* const* Glyphe(char c) {
    static const char* const vide[7] = {".....", ".....", ".....", ".....", ".....", ".....", "....."};
    static const char* const A[7] = {".###.", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"};
    static const char* const B[7] = {"####.", "#...#", "#...#", "####.", "#...#", "#...#", "####."};
    static const char* const C[7] = {".####", "#....", "#....", "#....", "#....", "#....", ".####"};
    static const char* const D[7] = {"####.", "#...#", "#...#", "#...#", "#...#", "#...#", "####."};
    static const char* const E[7] = {"#####", "#....", "#....", "####.", "#....", "#....", "#####"};
    static const char* const F[7] = {"#####", "#....", "#....", "####.", "#....", "#....", "#...."};
    static const char* const G[7] = {".####", "#....", "#....", "#..##", "#...#", "#...#", ".###."};
    static const char* const H[7] = {"#...#", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"};
    static const char* const I[7] = {"#####", "..#..", "..#..", "..#..", "..#..", "..#..", "#####"};
    static const char* const J[7] = {"....#", "....#", "....#", "....#", "#...#", "#...#", ".###."};
    static const char* const K[7] = {"#...#", "#..#.", "#.#..", "##...", "#.#..", "#..#.", "#...#"};
    static const char* const L[7] = {"#....", "#....", "#....", "#....", "#....", "#....", "#####"};
    static const char* const M[7] = {"#...#", "##.##", "#.#.#", "#.#.#", "#...#", "#...#", "#...#"};
    static const char* const N[7] = {"#...#", "##..#", "#.#.#", "#..##", "#...#", "#...#", "#...#"};
    static const char* const O[7] = {".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."};
    static const char* const P[7] = {"####.", "#...#", "#...#", "####.", "#....", "#....", "#...."};
    static const char* const Q[7] = {".###.", "#...#", "#...#", "#...#", "#.#.#", "#..#.", ".##.#"};
    static const char* const R[7] = {"####.", "#...#", "#...#", "####.", "#.#..", "#..#.", "#...#"};
    static const char* const S[7] = {".####", "#....", "#....", ".###.", "....#", "....#", "####."};
    static const char* const T[7] = {"#####", "..#..", "..#..", "..#..", "..#..", "..#..", "..#.."};
    static const char* const U[7] = {"#...#", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."};
    static const char* const V[7] = {"#...#", "#...#", "#...#", "#...#", "#...#", ".#.#.", "..#.."};
    static const char* const W[7] = {"#...#", "#...#", "#...#", "#.#.#", "#.#.#", "##.##", "#...#"};
    static const char* const X[7] = {"#...#", "#...#", ".#.#.", "..#..", ".#.#.", "#...#", "#...#"};
    static const char* const Y[7] = {"#...#", "#...#", ".#.#.", "..#..", "..#..", "..#..", "..#.."};
    static const char* const Z[7] = {"#####", "....#", "...#.", "..#..", ".#...", "#....", "#####"};
    static const char* const n0[7] = {".###.", "#...#", "#..##", "#.#.#", "##..#", "#...#", ".###."};
    static const char* const n1[7] = {"..#..", ".##..", "..#..", "..#..", "..#..", "..#..", ".###."};
    static const char* const n2[7] = {".###.", "#...#", "....#", "...#.", "..#..", ".#...", "#####"};
    static const char* const n3[7] = {"####.", "....#", "....#", ".###.", "....#", "....#", "####."};
    static const char* const n4[7] = {"...#.", "..##.", ".#.#.", "#..#.", "#####", "...#.", "...#."};
    static const char* const n5[7] = {"#####", "#....", "####.", "....#", "....#", "#...#", ".###."};
    static const char* const n6[7] = {"..##.", ".#...", "#....", "####.", "#...#", "#...#", ".###."};
    static const char* const n7[7] = {"#####", "....#", "...#.", "..#..", ".#...", ".#...", ".#..."};
    static const char* const n8[7] = {".###.", "#...#", "#...#", ".###.", "#...#", "#...#", ".###."};
    static const char* const n9[7] = {".###.", "#...#", "#...#", ".####", "....#", "...#.", ".##.."};
    static const char* const point[7] = {".....", ".....", ".....", ".....", ".....", ".....", "..#.."};
    static const char* const virgule[7] = {".....", ".....", ".....", ".....", ".....", "..#..", ".#..."};
    static const char* const deuxPts[7] = {".....", ".....", "..#..", ".....", "..#..", ".....", "....."};
    static const char* const tiret[7] = {".....", ".....", ".....", "#####", ".....", ".....", "....."};
    static const char* const exclam[7] = {"..#..", "..#..", "..#..", "..#..", "..#..", ".....", "..#.."};
    static const char* const interro[7] = {".###.", "#...#", "....#", "...#.", "..#..", ".....", "..#.."};
    static const char* const* const lettres[26] = {A, B, C, D, E, F, G, H, I, J, K, L, M,
                                                   N, O, P, Q, R, S, T, U, V, W, X, Y, Z};
    static const char* const* const chiffres[10] = {n0, n1, n2, n3, n4, n5, n6, n7, n8, n9};
    if (c >= 'A' && c <= 'Z') return lettres[c - 'A'];
    if (c >= 'a' && c <= 'z') return lettres[c - 'a'];
    if (c >= '0' && c <= '9') return chiffres[c - '0'];
    switch (c) {
        case '.': return point;
        case ',': return virgule;
        case ':': return deuxPts;
        case '-': return tiret;
        case '!': return exclam;
        case '?': return interro;
        default: return vide;
    }
}

// Coupe le texte en lignes de `colonnes` caracteres au plus, aux espaces.
inline std::vector<std::string> Lignes(const std::string& texte, size_t colonnes) {
    std::vector<std::string> lignes;
    std::string courante, mot;
    auto fermerMot = [&]() {
        if (mot.empty()) return;
        if (!courante.empty() && courante.size() + 1 + mot.size() > colonnes) {
            lignes.push_back(courante);
            courante.clear();
        }
        if (!courante.empty()) courante += ' ';
        courante += mot;
        mot.clear();
    };
    for (char c : texte) {
        if (c == ' ') fermerMot(); else mot += c;
    }
    fermerMot();
    if (!courante.empty()) lignes.push_back(courante);
    return lignes;
}

// Construit le panneau, centre en (centreX, centreY, z), face a +Z.
// hauteurLettreM : hauteur d'une lettre (7 cellules) en metres.
inline std::vector<CubeP> ConstruirePanneau(const std::string& texte, float hauteurLettreM, float centreX,
                                            float centreY, float z, size_t colonnes = 20) {
    std::vector<CubeP> cubes;
    const std::vector<std::string> lignes = Lignes(texte, colonnes);
    const float cellule = hauteurLettreM / 7.f;
    const float pasCar = 6.f * cellule;    // 5 colonnes + 1 d'espace
    const float pasLigne = 10.f * cellule; // 7 lignes + 3 d'interligne
    size_t largeurMax = 0;
    for (const auto& l : lignes) largeurMax = l.size() > largeurMax ? l.size() : largeurMax;
    const float largeur = largeurMax * pasCar;
    const float hauteur = lignes.size() * pasLigne;
    // la plaque du fond, un peu plus grande que le texte
    cubes.push_back({centreX, centreY, z - 0.008f, largeur + 4.f * cellule, hauteur + 2.f * cellule, 0.01f, true});
    const float x0 = centreX - largeur * 0.5f + cellule * 0.5f;
    const float y0 = centreY + hauteur * 0.5f - cellule * 0.5f - cellule;
    for (size_t l = 0; l < lignes.size(); ++l) {
        for (size_t i = 0; i < lignes[l].size(); ++i) {
            const char* const* g = Glyphe(lignes[l][i]);
            for (int r = 0; r < 7; ++r)
                for (int k = 0; k < 5; ++k)
                    if (g[r][k] == '#')
                        cubes.push_back({x0 + i * pasCar + k * cellule, y0 - l * pasLigne - r * cellule, z,
                                         cellule, cellule, 0.006f, false});
        }
    }
    return cubes;
}

}  // namespace panneau

#ifndef PANNEAU_SANS_BANC
int main() {
    // Le dispositif du moteur : un oeil de 720 pixels de haut, un champ vertical de 70 degres.
    const double densite = panneau::DensiteAngulaire(720, 70.0);
    const double referenceMm = 750.0;  // la distance du premier panneau
    const double hauteurMm = panneau::HauteurDeLettreMm(referenceMm, densite);
    const std::string texte = panneau::TexteDuPanneau();
    std::printf("texte : \"%s\" (%zu caracteres, limite 100 : %s)\n", texte.c_str(), texte.size(),
                panneau::TexteAcceptable(texte) ? "ok" : "TROP LONG");
    std::printf("densite angulaire : %.2f pixels par degre (le Quest 2 : 21)\n", densite);
    std::printf("hauteur de lettre calculee pour %.0f mm : %.1f mm (regle : distance / 57 * 21 / densite)\n",
                referenceMm, hauteurMm);
    const double distances[3] = {750.0, 1500.0, 3000.0};
    for (double d : distances) {
        const double px = panneau::PixelsDeLettre(hauteurMm, d, densite);
        const char* verdict = px >= 20.0 ? "LISIBLE" : (px >= 10.0 ? "PENIBLE" : "ILLISIBLE");
        std::printf("a %4.0f mm : lettre de %.1f mm = %.1f pixels de haut -> %s ; hauteur conseillee %.1f mm\n", d,
                    hauteurMm, px, verdict, panneau::HauteurDeLettreMm(d, densite));
    }
    const auto cubes = panneau::ConstruirePanneau(texte, (float)(hauteurMm / 1000.0), 0.f, 0.f, 0.f);
    std::printf("cubes a dessiner : %zu\n", cubes.size());
    return 0;
}
#endif
