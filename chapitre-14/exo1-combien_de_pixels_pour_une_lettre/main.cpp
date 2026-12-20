#include <iostream>
#include <string>

int main() {
    long long densite = 0;
    int n = 0;
    if (!(std::cin >> densite >> n)) n = 0;
    int lisibles = 0, illisibles = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long hauteur = 0, distance = 0;
        if (!(std::cin >> nom >> hauteur >> distance)) break;
        long long angle = 0, pixels = 0, minimale = 0;
        if (distance != 0) {
            angle = hauteur * 5700 / distance;  // centiemes de degre
            pixels = densite * angle / 100;
            minimale = distance / 57;
        }
        const char *verdict = "ILLISIBLE";
        if (distance != 0) {
            if (pixels >= 20) verdict = "LISIBLE";
            else if (pixels >= 10) verdict = "PENIBLE";
        }
        if (verdict[0] == 'L') ++lisibles;
        if (verdict[0] == 'I') ++illisibles;
        std::cout << nom << ' ' << angle << ' ' << pixels << ' ' << minimale << ' ' << verdict << '\n';
    }
    std::cout << "LISIBLES " << lisibles << '\n';
    std::cout << "ILLISIBLES " << illisibles << '\n';
    return 0;
}
