#include <iostream>
#include <string>
#include <vector>

// Une trame stereo : seul ce qui depend du point de vue double.
int main() {
    int n = 0;
    std::cin >> n;
    long long mono = 0;
    long long stereo = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long cout_us = 0;
        int depend = 0;
        std::cin >> nom >> cout_us >> depend;
        const long long bien = depend == 1 ? cout_us * 2 : cout_us;
        mono += cout_us;
        stereo += bien;
        std::cout << nom << " " << bien << "\n";
    }
    const long long fautif = mono * 2;
    std::cout << "MONO " << mono << "\n";
    std::cout << "STEREO " << stereo << "\n";
    std::cout << "FAUTIF " << fautif << "\n";
    std::cout << "GASPILLE " << fautif - stereo << "\n";
    return 0;
}
