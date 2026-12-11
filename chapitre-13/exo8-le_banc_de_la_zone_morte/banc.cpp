#include <cstdio>
#include "manche.h"

int main() {
    const float zone = 0.15f;
    const float vitesseMax = 2.5f;  // metres par seconde
    const float valeurs[] = {0.00f, 0.08f, 0.15f, 0.30f, 0.60f, 1.00f};
    // colonnes : valeur de manche, vitesse seuillee, vitesse retiree
    for (float v : valeurs) {
        std::printf("%.2f %.3f %.3f\n", v, VitesseSeuillee(v, zone, vitesseMax),
                    VitesseRetiree(v, zone, vitesseMax));
    }
    return 0;
}
