// Locomotion au manche : un DECALAGE DE MONDE, jamais une ecriture dans la
// pose. Ce fichier compile seul (clang++ -std=c++17 -Wall locomotion.cpp -o
// loco) et contient le banc qui compare la version naturelle (fautive) et la
// version corrigee. Dans le moteur, remplacer Vec3 par NkVec3f et la direction
// par nkxr::NkXrForward(views[0].orientation).
#include <cmath>
#include <cstdio>

struct Vec3 {
  float x, y, z;
};
inline Vec3 operator+(Vec3 a, Vec3 b) {
  return {a.x + b.x, a.y + b.y, a.z + b.z};
}
inline Vec3 operator*(Vec3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float Longueur(Vec3 a) {
  return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z);
}

// Ce que le suivi donne : la verite. On ne l'ecrit jamais.
struct PosesSuivies {
  Vec3 tete;
  Vec3 regard; // direction du regard (avant de la tete)
  Vec3 mainGauche;
  Vec3 mainDroite;
};

// VERSION FAUTIVE : le regard est employe tel quel.
// Elle plonge (regard en bas), monte (regard en haut), roule si la tete est
// inclinee (la droite redemandee a l'orientation est inclinee) et ne se protege
// pas du regard vertical.
Vec3 DeplacementNaturel(Vec3 regard, Vec3 droiteOrientation, float manX,
                        float manY, float dt, float vitesse) {
  return (regard * manY + droiteOrientation * manX) * (vitesse * dt);
}

// VERSION CORRIGEE : aplatir, renormaliser, garde-fou, droite par quart de
// tour.
bool DeplacementCorrige(Vec3 regard, float manX, float manY, float dt,
                        float vitesse, Vec3 &pas) {
  Vec3 avant = regard;
  avant.y = 0.f; // 1. aplatissement : on projette au sol
  const float longueur = Longueur(avant);
  if (longueur <=
      1e-4f) { // 2. garde-fou : regard vertical, deplacement inoperant
    pas = {0.f, 0.f, 0.f};
    return false;
  }
  avant = avant * (1.f / longueur); // 3. renormalisation : meme vitesse en
                                    // regardant en haut ou en bas
  const Vec3 droite = {
      -avant.z, 0.f,
      avant.x}; // 4. quart de tour dans le plan horizontal, jamais incline
  pas = (avant * manY + droite * manX) * (vitesse * dt);
  return true;
}

// Borne du pas de temps : une pause du debogueur ne doit pas teleporter
// l'utilisateur.
inline float BornerLePas(float dt) {
  return (dt < 0.f || dt > 0.25f) ? (1.f / 36.f) : dt;
}

// LE DECALAGE DE MONDE : on l'ajoute aux poses lues, avant de construire les
// cameras, et il s'applique a TOUT ce qui est ancre dans le monde : tete,
// mains, objets tenus. On n'ecrit rien dans PosesSuivies : on produit une copie
// decalee.
PosesSuivies AppliquerLeDecalage(const PosesSuivies &lues,
                                 Vec3 decalageDuMonde) {
  PosesSuivies p = lues;
  p.tete = lues.tete + decalageDuMonde;
  p.mainGauche =
      lues.mainGauche +
      decalageDuMonde; // sans cette ligne les mains restent ou le monde etait
  p.mainDroite = lues.mainDroite + decalageDuMonde;
  return p;
}

#ifndef LOCOMOTION_SANS_BANC
int main() {
  const float vitesse = 2.5f;
  const float dt = BornerLePas(1.f / 72.f);
  // Regard a 45 degres vers le bas, manche pousse a fond vers l'avant, pendant
  // une seconde.
  const Vec3 regardBas = {0.f, -0.7071f, -0.7071f};
  const Vec3 droiteInclinee = {0.7071f, 0.f, 0.f};
  Vec3 tete = {0.f, 1.7f, 0.f};
  Vec3 teteNaturelle = tete;
  Vec3 monde = {0.f, 0.f, 0.f};
  for (int i = 0; i < 72; ++i) {
    teteNaturelle =
        teteNaturelle +
        DeplacementNaturel(regardBas, droiteInclinee, 0.f, 1.f, dt, vitesse);
    Vec3 pas;
    if (DeplacementCorrige(regardBas, 0.f, 1.f, dt, vitesse, pas))
      monde = monde + pas;
  }
  const PosesSuivies lues = {
      tete, regardBas, {-0.3f, 1.2f, -0.3f}, {0.3f, 1.2f, -0.3f}};
  const PosesSuivies finale = AppliquerLeDecalage(lues, monde);
  std::printf("naturel : hauteur de la tete %.3f m, avance %.3f m\n",
              teteNaturelle.y, -teteNaturelle.z);
  std::printf("corrige : hauteur de la tete %.3f m, avance %.3f m\n",
              finale.tete.y, -finale.tete.z);
  std::printf("corrige : main droite en %.3f %.3f %.3f (suit le monde)\n",
              finale.mainDroite.x, finale.mainDroite.y, finale.mainDroite.z);
  const PosesSuivies verticale = lues;
  Vec3 pas;
  std::printf("regard vertical : deplacement %s\n",
              DeplacementCorrige({0.f, -1.f, 0.f}, 0.f, 1.f, dt, vitesse, pas)
                  ? "applique"
                  : "inoperant");
  (void)verticale;
  return 0;
}
#endif