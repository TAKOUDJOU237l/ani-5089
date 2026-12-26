// Vérifie que chaque donnée part par le bon canal : état -> non fiable, événement -> fiable.
#include <iostream>
#include <string>

int main() {
    int n = 0;
    if (!(std::cin >> n)) n = 0;
    int fautes = 0, correctes = 0;
    for (int i = 0; i < n; ++i) {
        std::string donnee, canal;
        std::cin >> donnee >> canal;
        const bool etat = donnee == "POSE_TETE" || donnee == "POSE_MAINS";
        const bool evenement = donnee == "OBJET_PRIS" || donnee == "MUR_POSE" || donnee == "ARRIVEE";
        if (!etat && !evenement) {
            std::cout << donnee << " INCONNUE INCONNU\n"; // ne compte nulle part
            continue;
        }
        const bool fiable = canal == "FIABLE";
        const char *verdict = "OK";
        if (etat && fiable) verdict = "TROP CHER";
        else if (evenement && !fiable) verdict = "PERDU UN JOUR";
        if (verdict[0] == 'O') ++correctes; else ++fautes;
        std::cout << donnee << ' ' << (etat ? "ETAT" : "EVENEMENT") << ' ' << verdict << '\n';
    }
    std::cout << "FAUTES " << fautes << '\n';
    std::cout << "CORRECTES " << correctes << '\n';
    return 0;
}
