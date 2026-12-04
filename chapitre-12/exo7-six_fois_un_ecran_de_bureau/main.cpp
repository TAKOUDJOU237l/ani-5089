#include <iostream>
#include <string>

// Debit de pixels par seconde, compare a une reference (rapport en centiemes).
int main() {
    long long rl = 0, rh = 0, ry = 0, rhz = 0;
    int n = 0;
    std::cin >> rl >> rh >> ry >> rhz >> n;
    const long long reference = rl * rh * ry * rhz;
    int plusLourds = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long l = 0, h = 0, yeux = 0, hz = 0;
        std::cin >> nom >> l >> h >> yeux >> hz;
        const long long debit = l * h * yeux * hz;  // quatre facteurs avant de diviser
        const long long rapport = reference == 0 ? 0 : debit * 100 / reference;
        if (rapport >= 200) ++plusLourds;
        std::cout << nom << " " << debit << " " << rapport << "\n";
    }
    std::cout << "REFERENCE " << reference << "\n";
    std::cout << "PLUS LOURDS " << plusLourds << "\n";
    return 0;
}
