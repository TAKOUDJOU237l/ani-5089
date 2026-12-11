#pragma once
#include <cmath>

// Deux traitements de la zone morte, volontairement separes.
// manche : de -1 a 1. zone : entre 0 et 1 exclu. vitesseMax : metres par seconde.

// 1) Le seuillage : on ignore les petites valeurs, sans rien retirer.
//    Au seuil, la vitesse SAUTE de 0 a zone * vitesseMax.
inline float VitesseSeuillee(float manche, float zone, float vitesseMax) {
    const float absolue = std::fabs(manche);
    if (absolue < zone) return 0.f;
    return (manche < 0.f ? -1.f : 1.f) * vitesseMax * absolue;
}

// 2) La zone morte retiree : on retire la zone puis on remet le reste a l'echelle.
//    Au seuil, la vitesse repart de zero et rejoint vitesseMax quand le manche vaut 1.
inline float VitesseRetiree(float manche, float zone, float vitesseMax) {
    const float absolue = std::fabs(manche);
    if (absolue < zone) return 0.f;
    if (zone >= 1.f) return (manche < 0.f ? -1.f : 1.f) * vitesseMax;
    return (manche < 0.f ? -1.f : 1.f) * vitesseMax * (absolue - zone) / (1.f - zone);
}
