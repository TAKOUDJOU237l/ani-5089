#include <iostream>

long long Aimanter(long long p, long long q)
{
    if (q <= 0)
    {
        return p;
    }
    long long signe = 1;
    if (p < 0)
    {
        signe = -1;
        p = -p;
    }
    long long r = ((2 * p + q) / (2 * q)) * q;
    return signe * r;
}

long long Absolu(long long v)
{
    if (v < 0)
    {
        return -v;
    }
    return v;
}

int main()
{
    long long pasA = 0;
    long long pasB = 0;
    int n = 0;
    std::cin >> pasA >> pasB >> n;
    int deplaces = 0;
    long long ecart = 0;
    for (int i = 0; i < n; i++)
    {
        long long p = 0;
        std::cin >> p;
        long long a = Aimanter(p, pasA);
        long long b = Aimanter(p, pasB);
        if (a != p)
        {
            deplaces++;
        }
        ecart += Absolu(a - p);
        std::cout << p << " " << a << " " << b << "\n";
    }
    std::cout << "DEPLACES " << deplaces << "\n";
    std::cout << "ECART " << ecart << "\n";
    return 0;
}
