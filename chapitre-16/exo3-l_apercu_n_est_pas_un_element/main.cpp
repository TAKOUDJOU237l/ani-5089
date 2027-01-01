#include <iostream>

int main()
{
    int n = 0;
    std::cin >> n;
    bool enCours = false;
    long long depart = 0;
    long long coin = 0;
    int murs = 0;
    int apercus = 0;
    for (int i = 1; i <= n; i++)
    {
        int courant = 0;
        int change = 0;
        long long x = 0;
        std::cin >> courant >> change >> x;
        if (courant == 1 && change == 1)
        {
            depart = x;
            coin = x;
            enCours = true;
            std::cout << i << " DEPART " << x << "\n";
        }
        else if (enCours && courant == 1)
        {
            coin = x;
            apercus++;
            std::cout << i << " APERCU " << depart << " " << coin << "\n";
        }
        else if (enCours && courant == 0)
        {
            murs++;
            enCours = false;
            std::cout << i << " MUR " << depart << " " << coin << "\n";
        }
        else
        {
            std::cout << i << " RIEN\n";
        }
    }
    std::cout << "MURS " << murs << "\n";
    std::cout << "APERCUS " << apercus << "\n";
    return 0;
}
