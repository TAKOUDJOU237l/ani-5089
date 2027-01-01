#include <iostream>
#include <string>

std::string Symptome(const std::string& nom)
{
    if (nom == "RESEAU")
    {
        return "PERSONNE NE VOUS VOIT";
    }
    if (nom == "STOCKAGE")
    {
        return "SAUVEGARDE MUETTE";
    }
    if (nom == "SUIVI_DES_MAINS")
    {
        return "MAINS IMMOBILES";
    }
    if (nom == "MICRO")
    {
        return "VOIX ABSENTE";
    }
    return "INCONNU";
}

int main()
{
    int n = 0;
    std::cin >> n;
    int deTrop = 0;
    int oubliees = 0;
    for (int i = 0; i < n; i++)
    {
        std::string nom;
        int demandee = 0;
        int employee = 0;
        std::cin >> nom >> demandee >> employee;
        std::string verdict = "SANS OBJET";
        std::string symptome = "-";
        if (demandee == 1 && employee == 1)
        {
            verdict = "OK";
        }
        else if (demandee == 1)
        {
            verdict = "DE TROP";
            deTrop++;
        }
        else if (employee == 1)
        {
            verdict = "OUBLIEE";
            symptome = Symptome(nom);
            oubliees++;
        }
        std::cout << nom << " " << verdict << " " << symptome << "\n";
    }
    std::cout << "DE TROP " << deTrop << "\n";
    std::cout << "OUBLIEES " << oubliees << "\n";
    return 0;
}
