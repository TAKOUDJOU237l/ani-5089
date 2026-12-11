#include <iostream>

int main() {
    long long maxi = 0, duree = 0, pas = 0;
    int n = 0;
    if (!(std::cin >> maxi >> duree >> pas >> n)) n = 0;
    long long incr = duree > 0 ? maxi * pas / duree : maxi;
    if (maxi != 0 && incr < 1) incr = 1;  // au moins 1, sinon le vignettage ne bouge jamais
    long long intensite = 0;
    int plein = 0, pleines = 0;
    for (int i = 1; i <= n; ++i) {
        int bouge = 0;
        if (!(std::cin >> bouge)) break;
        if (bouge) {
            intensite += incr;
            if (intensite > maxi) intensite = maxi;
        } else {
            intensite -= incr;
            if (intensite < 0) intensite = 0;
        }
        if (intensite == maxi) {
            ++pleines;
            if (plein == 0) plein = i;
        }
        std::cout << i << ' ' << intensite << '\n';
    }
    std::cout << "PLEIN " << plein << '\n';
    std::cout << "PLEINES " << pleines << '\n';
    return 0;
}
