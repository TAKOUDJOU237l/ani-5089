// Interpole une position entre les paquets reçus.
#include <iostream>
#include <vector>

int main() {
    long long images = 0;
    int n = 0;
    std::cin >> images >> n;
    std::vector<long long> p(n);
    for (int i = 0; i < n; ++i) std::cin >> p[i];
    long long numero = 0, saut = 0;
    for (int s = 0; s + 1 < n; ++s) {
        const long long depart = p[s], arrivee = p[s + 1];
        for (long long i = 0; i < images; ++i) {
            std::cout << numero++ << ' ' << i * 1000 / images << ' '
                      << depart + (arrivee - depart) * i / images << '\n';
        }
        long long ecart = arrivee - depart;
        if (ecart < 0) ecart = -ecart;
        if (ecart > saut) saut = ecart;
    }
    if (n >= 1) std::cout << numero++ << " 1000 " << p[n - 1] << '\n'; // ligne finale, une seule fois
    std::cout << "IMAGES " << numero << '\n';
    std::cout << "SAUT " << saut << '\n';
    return 0;
}
