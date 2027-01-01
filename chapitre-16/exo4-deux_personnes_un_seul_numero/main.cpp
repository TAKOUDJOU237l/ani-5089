#include <iostream>
#include <map>
#include <set>

int main()
{
    long long base = 0;
    int n = 0;
    std::cin >> base >> n;
    std::set<long long> prefixes;
    std::map<long long, std::set<long long>> locaux;
    int collisions = 0;
    int doublons = 0;
    for (int i = 0; i < n; i++)
    {
        long long participant = 0;
        long long local = 0;
        std::cin >> participant >> local;
        long long prefixe = participant * base + local;
        const char* verdict = "OK";
        if (prefixes.count(prefixe) > 0)
        {
            verdict = "DOUBLON";
            doublons++;
        }
        else
        {
            bool autre = false;
            for (long long p : locaux[local])
            {
                if (p != participant)
                {
                    autre = true;
                }
            }
            if (autre)
            {
                verdict = "COLLISION EVITEE";
                collisions++;
            }
        }
        prefixes.insert(prefixe);
        locaux[local].insert(participant);
        std::cout << participant << " " << local << " " << local << " " << prefixe
                  << " " << verdict << "\n";
    }
    std::cout << "COLLISIONS EVITEES " << collisions << "\n";
    std::cout << "DOUBLONS " << doublons << "\n";
    return 0;
}
