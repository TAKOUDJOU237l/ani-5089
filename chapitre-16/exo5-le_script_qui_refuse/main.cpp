#include <iostream>
#include <string>

int main()
{
    int n = 0;
    std::cin >> n;
    int arrets = 0;
    int passes = 0;
    for (int i = 0; i < n; i++)
    {
        std::string nom;
        std::string config;
        int cle = 0;
        int depot = 0;
        int journal = 0;
        int appareils = 0;
        std::cin >> nom >> config >> cle >> depot >> journal >> appareils;
        std::string verdict;
        if (config != "Release")
        {
            verdict = "ARRET CONFIGURATION";
        }
        else if (cle == 0)
        {
            verdict = "ARRET SANS CLE";
        }
        else if (depot == 1)
        {
            verdict = "ARRET CLE DANS LE DEPOT";
        }
        else if (appareils == 0)
        {
            verdict = "ARRET AUCUN APPAREIL";
        }
        else if (appareils > 1)
        {
            verdict = "ARRET PLUSIEURS APPAREILS";
        }
        else if (journal == 0)
        {
            verdict = "PASSE AVEC RAPPEL";
        }
        else
        {
            verdict = "PASSE";
        }
        if (verdict.compare(0, 5, "ARRET") == 0)
        {
            arrets++;
        }
        else
        {
            passes++;
        }
        std::cout << nom << " " << verdict << "\n";
    }
    std::cout << "ARRETS " << arrets << "\n";
    std::cout << "PASSES " << passes << "\n";
    return 0;
}
