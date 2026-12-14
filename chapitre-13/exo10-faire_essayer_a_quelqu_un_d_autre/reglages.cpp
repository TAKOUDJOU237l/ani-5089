// Les quatre reglages du chapitre, proposes AVANT la premiere experience.
// Compile seul : clang++ -std=c++17 -Wall reglages.cpp -o reglages
#include <iostream>

enum class Deplacement { Teleportation, Continu };
enum class Rotation { Crans, Continue };

struct Reglages {
  Deplacement deplacement = Deplacement::Teleportation; // defaut prudent
  Rotation rotation = Rotation::Crans;                  // defaut prudent
  int angleDesCrans = 30;                               // degres : 15, 30, 45
  bool vignettage = true;                               // actif et modere
};

// Posee au demarrage, avant toute scene : celui qui a besoin du reglage est
// deja malade quand il le cherche.
Reglages ProposerLesReglages(std::istream &in, std::ostream &out) {
  Reglages r;
  int c = 0;
  out << "Deplacement : 1 = teleportation (conseille), 2 = continu\n";
  if (in >> c && c == 2)
    r.deplacement = Deplacement::Continu;
  out << "Rotation : 1 = par crans (conseille), 2 = continue\n";
  if (in >> c && c == 2)
    r.rotation = Rotation::Continue;
  out << "Angle des crans en degres : 15, 30 ou 45\n";
  if (in >> c && (c == 15 || c == 30 || c == 45))
    r.angleDesCrans = c;
  out << "Vignettage : 1 = actif (conseille), 0 = inactif\n";
  if (in >> c)
    r.vignettage = (c != 0);
  return r;
}

int main() {
  const Reglages r = ProposerLesReglages(std::cin, std::cout);
  std::cout << "deplacement "
            << (r.deplacement == Deplacement::Teleportation ? "teleportation"
                                                            : "continu")
            << '\n';
  std::cout << "rotation "
            << (r.rotation == Rotation::Crans ? "crans" : "continue") << '\n';
  std::cout << "crans " << r.angleDesCrans << '\n';
  std::cout << "vignettage " << (r.vignettage ? "actif" : "inactif") << '\n';
  return 0;
}