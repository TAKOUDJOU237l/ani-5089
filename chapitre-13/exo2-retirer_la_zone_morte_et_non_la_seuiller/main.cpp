#include <iostream>

int main() {
    long long zone = 0, maximum = 0;
    int n = 0;
    if (!(std::cin >> zone >> maximum >> n)) n = 0;
    int morts = 0;
    long long ecart = 0;
    for (int i = 0; i < n; ++i) {
        long long manche = 0;
        if (!(std::cin >> manche)) break;
        const long long signe = manche < 0 ? -1 : 1;
        const long long absolue = manche < 0 ? -manche : manche;
        long long seuillee = 0;
        long long retiree = 0;
        if (absolue < zone) {
            ++morts;
        } else {
            seuillee = maximum * absolue / 1000;
            if (zone >= 1000) {
                retiree = maximum;
            } else {
                retiree = maximum * (absolue - zone) / (1000 - zone);
            }
        }
        seuillee *= signe;
        retiree *= signe;
        long long d = seuillee - retiree;
        if (d < 0) d = -d;
        ecart += d;
        std::cout << seuillee << ' ' << retiree << '\n';
    }
    std::cout << "MORTS " << morts << '\n';
    std::cout << "ECART " << ecart << '\n';
    return 0;
}
