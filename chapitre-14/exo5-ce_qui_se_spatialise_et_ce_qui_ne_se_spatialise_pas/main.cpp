#include <iostream>
#include <string>

int main() {
    long long salle = 0;
    int n = 0;
    if (!(std::cin >> salle >> n)) n = 0;
    int fautes = 0, correctes = 0;
    for (int i = 0; i < n; ++i) {
        std::string son;
        int spatialise = 0;
        long long portee = 0;
        if (!(std::cin >> son >> spatialise >> portee)) break;
        bool connu = true, doitEtre = false;
        if (son == "PORTE_QUI_GRINCE" || son == "PAS_DANS_LE_COULOIR" || son == "PLUIE") {
            doitEtre = true;
        } else if (son == "MUSIQUE_AMBIANCE" || son == "CLIC_INTERFACE" || son == "VOIX_NARRATION") {
            doitEtre = false;
        } else {
            connu = false;
        }
        const char *verdict = "OK";
        if (!connu) {
            verdict = "INCONNU";
        } else if (doitEtre && spatialise == 0) {
            verdict = "A SPATIALISER";
            ++fautes;
        } else if (!doitEtre && spatialise != 0) {
            verdict = "SPATIALISE A TORT";
            ++fautes;
        } else if (doitEtre && portee > 5 * salle) {
            verdict = "PORTEE TROP GRANDE";
            ++fautes;
        } else {
            ++correctes;
        }
        std::cout << son << ' ' << verdict << '\n';
    }
    std::cout << "FAUTES " << fautes << '\n';
    std::cout << "CORRECTES " << correctes << '\n';
    return 0;
}
