// Decouverte d'un hote sur le reseau local, sans saisir d'adresse IP.
//  - deux ports : balises (7778) et jeu (7777), pour ne pas melanger les deux a chaque paquet ;
//  - une balise par seconde, envoyee par l'hote ;
//  - sockets NON BLOQUANTS : la boucle ne s'arrete jamais en attendant un paquet ;
//  - le client dedoublonne par adresse et garde l'age de la derniere balise de chaque hote ;
//    un hote sans nouvelle depuis la peremption (5 s) disparait : personne ne dit qu'il est parti ;
//  - secours : --manuel <adresse> demande directement a l'hote de se presenter (reseau qui ne diffuse pas).
//
// Compiler (Linux / macOS) : clang++ -std=c++17 -Wall decouverte.cpp -o decouverte
// Compiler (Windows, llvm-mingw) : clang++ -std=c++17 -Wall decouverte.cpp -o decouverte.exe -lws2_32
//
// Utilisation :
//   decouverte hote <nom> [--cible adresse] [--duree secondes]
//   decouverte client [--duree secondes] [--peremption ms] [--manuel adresse] [--suivi]
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET Sock;
static void FermerSock(Sock s) { closesocket(s); }
static bool MettreNonBloquant(Sock s) { u_long un = 1; return ioctlsocket(s, FIONBIO, &un) == 0; }
static bool Initialiser() { WSADATA d; return WSAStartup(MAKEWORD(2, 2), &d) == 0; }
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int Sock;
static const Sock INVALID_SOCKET = -1;
static void FermerSock(Sock s) { close(s); }
static bool MettreNonBloquant(Sock s) { return fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK) == 0; }
static bool Initialiser() { return true; }
#endif

constexpr unsigned short kPortBalise = 7778; // les balises
constexpr unsigned short kPortJeu = 7777;    // le jeu (les poses viendront ici)

using Horloge = std::chrono::steady_clock;
static long long MsDepuis(Horloge::time_point t0) {
    return std::chrono::duration_cast<std::chrono::milliseconds>(Horloge::now() - t0).count();
}

static Sock CreerUdp(unsigned short portLocal, bool diffusion) {
    Sock s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) return INVALID_SOCKET;
    int oui = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&oui, sizeof(oui));
    if (diffusion) setsockopt(s, SOL_SOCKET, SO_BROADCAST, (const char *)&oui, sizeof(oui));
    if (portLocal != 0) {
        sockaddr_in a;
        std::memset(&a, 0, sizeof(a));
        a.sin_family = AF_INET;
        a.sin_addr.s_addr = htonl(INADDR_ANY);
        a.sin_port = htons(portLocal);
        if (bind(s, (sockaddr *)&a, sizeof(a)) != 0) { FermerSock(s); return INVALID_SOCKET; }
    }
    if (!MettreNonBloquant(s)) { FermerSock(s); return INVALID_SOCKET; }
    return s;
}

static bool Adresse(const char *ip, unsigned short port, sockaddr_in &a) {
    std::memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    return inet_pton(AF_INET, ip, &a.sin_addr) == 1;
}

// Un seul appel, jamais bloquant : renvoie false s'il n'y a rien a lire.
static bool Recevoir(Sock s, std::string &texte, sockaddr_in &de) {
    char tampon[256];
    socklen_t n = sizeof(de);
    const int r = (int)recvfrom(s, tampon, sizeof(tampon) - 1, 0, (sockaddr *)&de, &n);
    if (r <= 0) return false;
    tampon[r] = 0;
    texte = tampon;
    return true;
}

static void Dormir(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }

static const char *Arg(int argc, char **argv, const char *nom, const char *defaut) {
    for (int i = 0; i + 1 < argc; ++i) if (std::strcmp(argv[i], nom) == 0) return argv[i + 1];
    return defaut;
}
static bool Drapeau(int argc, char **argv, const char *nom) {
    for (int i = 0; i < argc; ++i) if (std::strcmp(argv[i], nom) == 0) return true;
    return false;
}

// ------------------------------------------------------------------------------ hote
static int Hote(int argc, char **argv) {
    const std::string nom = argc > 2 ? argv[2] : "hote";
    const char *cible = Arg(argc, argv, "--cible", "255.255.255.255"); // diffusion par defaut
    const long long duree = std::atoll(Arg(argc, argv, "--duree", "0")) * 1000;
    sockaddr_in destBalise;
    if (!Adresse(cible, kPortBalise, destBalise)) { std::fprintf(stderr, "adresse de cible invalide\n"); return 1; }
    Sock envoi = CreerUdp(0, true);      // balises
    Sock jeu = CreerUdp(kPortJeu, false); // ecoute du port de jeu (demandes manuelles)
    if (envoi == INVALID_SOCKET || jeu == INVALID_SOCKET) { std::fprintf(stderr, "socket impossible\n"); return 1; }
    const std::string balise = "VR15 " + nom + " " + std::to_string(kPortJeu);
    const Horloge::time_point debut = Horloge::now();
    long long derniereBalise = -1000000;
    std::fprintf(stderr, "hote %s : balise toutes les secondes vers %s:%d, jeu sur le port %d\n", nom.c_str(), cible, kPortBalise, kPortJeu);
    while (duree == 0 || MsDepuis(debut) < duree) {
        const long long t = MsDepuis(debut);
        if (t - derniereBalise >= 1000) { // une balise par seconde
            sendto(envoi, balise.c_str(), (int)balise.size(), 0, (sockaddr *)&destBalise, sizeof(destBalise));
            derniereBalise = t;
        }
        std::string texte;
        sockaddr_in de;
        while (Recevoir(jeu, texte, de)) { // "VR15?" : quelqu'un nous cherche directement
            if (texte == "VR15?") sendto(jeu, balise.c_str(), (int)balise.size(), 0, (sockaddr *)&de, sizeof(de));
        }
        Dormir(10);
    }
    FermerSock(envoi);
    FermerSock(jeu);
    return 0;
}

// ---------------------------------------------------------------------------- client
struct Connu {
    std::string adresse, nom;
    int port;
    Horloge::time_point derniere;
};

static void Afficher(const std::vector<Connu> &liste) {
    for (const Connu &c : liste)
        std::printf("hote : %s, port : %d, age : %lld\n", c.nom.c_str(), c.port, MsDepuis(c.derniere));
    std::fflush(stdout);
}

static int Client(int argc, char **argv) {
    const long long duree = std::atoll(Arg(argc, argv, "--duree", "10")) * 1000;
    const long long peremption = std::atoll(Arg(argc, argv, "--peremption", "5000"));
    const char *manuel = Arg(argc, argv, "--manuel", nullptr);
    const bool suivi = Drapeau(argc, argv, "--suivi");
    Sock s = CreerUdp(kPortBalise, true);
    if (s == INVALID_SOCKET) { std::fprintf(stderr, "impossible d'ecouter le port %d\n", kPortBalise); return 1; }
    std::vector<Connu> liste;
    const Horloge::time_point debut = Horloge::now();
    long long dernierAffichage = 0;
    long long dernierManuel = -1000000;
    while (MsDepuis(debut) < duree) {
        if (manuel != nullptr && MsDepuis(debut) - dernierManuel >= 1000) {
            // secours : on parle directement a l'adresse saisie, une demande par seconde
            sockaddr_in a;
            if (!Adresse(manuel, kPortJeu, a)) {
                std::fprintf(stderr, "adresse manuelle invalide\n");
                return 1;
            }
            sendto(s, "VR15?", 5, 0, (sockaddr *)&a, sizeof(a));  // la reponse revient sur ce socket
            dernierManuel = MsDepuis(debut);
        }
        std::string texte;
        sockaddr_in de;
        while (Recevoir(s, texte, de)) {
            char nom[128];
            int port = 0;
            if (std::sscanf(texte.c_str(), "VR15 %127s %d", nom, &port) != 2) continue; // pas une balise : ignore
            char ip[64];
            inet_ntop(AF_INET, &de.sin_addr, ip, sizeof(ip));
            bool trouve = false;
            for (Connu &c : liste) // on dedoublonne par adresse
                if (c.adresse == ip) { c.nom = nom; c.port = port; c.derniere = Horloge::now(); trouve = true; }
            if (!trouve) liste.push_back({ ip, nom, port, Horloge::now() });
        }
        for (std::size_t i = 0; i < liste.size();) // un hote qui se tait disparait
            if (MsDepuis(liste[i].derniere) > peremption) liste.erase(liste.begin() + i); else ++i;
        const long long t = MsDepuis(debut);
        if (suivi && t - dernierAffichage >= 1000) {
            std::printf("--- t = %lld ms, %d hote(s) visible(s)\n", t, (int)liste.size());
            Afficher(liste);
            dernierAffichage = t;
        }
        Dormir(10);
    }
    if (!suivi) Afficher(liste);
    FermerSock(s);
    return 0;
}

int main(int argc, char **argv) {
    if (!Initialiser()) return 1;
    if (argc >= 2 && std::strcmp(argv[1], "hote") == 0) return Hote(argc, argv);
    if (argc >= 2 && std::strcmp(argv[1], "client") == 0) return Client(argc, argv);
    std::fprintf(stderr, "usage : decouverte hote <nom> [--cible adresse] [--duree s]\n        decouverte client [--duree s] [--peremption ms] [--manuel adresse] [--suivi]\n");
    return 1;
}