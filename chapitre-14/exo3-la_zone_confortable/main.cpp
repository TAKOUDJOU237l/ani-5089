#include <iostream>
#include <string>

int main() {
    int n = 0;
    if (!(std::cin >> n)) n = 0;
    int confortables = 0, tropPres = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long distance = 0, caracteres = 0;
        if (!(std::cin >> nom >> distance >> caracteres)) break;
        const char *verdict = "OK";
        if (distance < 750) {
            verdict = "TROP PRES";
            ++tropPres;
        } else if (distance > 3000) {
            verdict = "TROP LOIN";
        } else if (caracteres > 100) {
            verdict = "TROP DENSE";
        } else {
            ++confortables;
        }
        std::cout << nom << ' ' << verdict << '\n';
    }
    std::cout << "CONFORTABLES " << confortables << '\n';
    std::cout << "TROP PRES " << tropPres << '\n';
    return 0;
}
