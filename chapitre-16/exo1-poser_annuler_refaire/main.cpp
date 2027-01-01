#include <iostream>
#include <string>
#include <vector>

struct Commande
{
    long long avantPos;
    int avantPresent;
    long long apresPos;
    int apresPresent;
};

int main()
{
    int n = 0;
    std::cin >> n;
    long long pos = 0;
    int present = 0;
    std::vector<Commande> faites;
    std::vector<Commande> defaites;
    int refus = 0;
    for (int i = 1; i <= n; i++)
    {
        std::string action;
        std::cin >> action;
        long long x = 0;
        bool refuse = false;
        std::string raison;
        if (action == "POSER" || action == "DEPLACER")
        {
            std::cin >> x;
            if (action == "DEPLACER" && present == 0)
            {
                refuse = true;
                raison = "ABSENT";
            }
            else
            {
                Commande c;
                c.avantPos = pos;
                c.avantPresent = present;
                pos = x;
                present = 1;
                c.apresPos = pos;
                c.apresPresent = present;
                faites.push_back(c);
                defaites.clear();
            }
        }
        else if (action == "ANNULER")
        {
            if (faites.empty())
            {
                refuse = true;
                raison = "RIEN AVANT";
            }
            else
            {
                Commande c = faites.back();
                faites.pop_back();
                pos = c.avantPos;
                present = c.avantPresent;
                defaites.push_back(c);
            }
        }
        else if (action == "REFAIRE")
        {
            if (defaites.empty())
            {
                refuse = true;
                raison = "RIEN APRES";
            }
            else
            {
                Commande c = defaites.back();
                defaites.pop_back();
                pos = c.apresPos;
                present = c.apresPresent;
                faites.push_back(c);
            }
        }
        if (refuse)
        {
            refus++;
            std::cout << i << " " << action << " REFUSE " << raison << "\n";
        }
        else
        {
            std::cout << i << " " << action << " " << pos << " " << present << " "
                      << faites.size() << "\n";
        }
    }
    std::cout << "REFUS " << refus << "\n";
    std::cout << "HISTORIQUE " << faites.size() << "\n";
    return 0;
}
