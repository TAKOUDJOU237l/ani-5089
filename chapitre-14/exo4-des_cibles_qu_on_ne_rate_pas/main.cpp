#include <iostream>
#include <string>

int main() {
    long long facteur = 0, reference = 0;
    int n = 0;
    if (!(std::cin >> facteur >> reference >> n)) n = 0;
    const long long angleMinimal = facteur * reference;
    int tropPetites = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long largeur = 0, distance = 0;
        if (!(std::cin >> nom >> largeur >> distance)) break;
        const long long angle = distance != 0 ? largeur * 5700 / distance : 0;
        const long long largeurMinimale = angleMinimal * distance / 5700;
        const bool assez = angle >= angleMinimal;
        if (!assez) ++tropPetites;
        std::cout << nom << ' ' << angle << ' ' << largeurMinimale << ' '
                  << (assez ? "ASSEZ GRANDE" : "TROP PETITE") << '\n';
    }
    std::cout << "TROP PETITES " << tropPetites << '\n';
    std::cout << "MINIMUM ANGLE " << angleMinimal << '\n';
    return 0;
}
