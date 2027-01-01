#include <iostream>
#include <string>

int main()
{
    long long facteur = 0;
    int n = 0;
    std::cin >> facteur >> n;
    int sains = 0;
    long long total = 0;
    for (int i = 0; i < n; i++)
    {
        std::string nom;
        std::string config;
        long long exe = 0;
        long long origines = 0;
        long long employees = 0;
        int livre = 0;
        long long autres = 0;
        std::cin >> nom >> exe >> config >> origines >> employees >> livre >> autres;
        long long exeLivre = exe;
        if (config != "Release")
        {
            exeLivre = exe * facteur / 100;
        }
        long long textures = employees;
        if (livre == 1)
        {
            textures = origines;
        }
        long long livree = exeLivre + textures + autres;
        long long attendue = exe + employees + autres;
        long long ratio = 0;
        if (attendue > 0)
        {
            ratio = livree * 100 / attendue;
        }
        std::string verdict = "DIX FOIS";
        if (ratio <= 120)
        {
            verdict = "SAIN";
            sains++;
        }
        else if (ratio <= 500)
        {
            verdict = "GROS";
        }
        total += livree;
        std::cout << nom << " " << livree << " " << attendue << " " << ratio << " "
                  << verdict << "\n";
    }
    std::cout << "SAINS " << sains << "\n";
    std::cout << "TOTAL " << total << "\n";
    return 0;
}
