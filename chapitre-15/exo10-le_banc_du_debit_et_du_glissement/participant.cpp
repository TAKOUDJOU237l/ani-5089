// Participant : deux personnes se voient mutuellement, chacune représentée par trois cubes.
//
// Chaque instance :
//   - envoie sa pose (tête et deux mains) en UDP, vingt fois par seconde ;
//   - reçoit celles des autres, jette les paquets plus anciens que le dernier appliqué ;
//   - IGNORE les paquets dont l'identifiant est le sien (sinon on dessine sa propre tête, à l'endroit
//     exact des yeux) ;
//   - dessine chaque participant distant avec trois cubes orientés (une tête aplatie et deux mains
//     allongées), un repère de regard sur la face avant de la tête, et une couleur par identifiant.
//
// Utilisation (deux fenêtres sur le même ordinateur, ou deux ordinateurs avec --adresse) :
//   Participant.exe --moi 1 --vers 2
//   Participant.exe --moi 2 --vers 1
// Options : --images N, --adresse A.B.C.D (machine de l'autre, défaut 127.0.0.1),
//           --cadence N (envois par seconde, défaut 20),
//           --sans-interpolation (affiche la dernière pose reçue telle quelle : la saccade),
//           --trace (dessine les dernières positions AFFICHÉES de la main droite de l'autre),
//           --balade (ma main droite fait un va-et-vient de 80 cm en 3 s : MOUVEMENT SCRIPTÉ),
//           --releve (écrit interpolation.txt : 24 images consécutives, mesurées),
//           --echo (s'envoie aussi à soi-même : simule une diffusion qui revient à l'expéditeur),
//           --sans-filtre (ne filtre PAS son propre identifiant : reproduit le bogue).
// Placer chaque participant dans la salle avec NK_XR_SIM_POSE="yaw,pitch,x,y,z" avant de lancer.
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#undef DrawText  // windows.h renomme DrawText en DrawTextW : on le défait avant les en-têtes du moteur
#pragma comment(lib, "ws2_32")
typedef SOCKET Sock;
static void FermerSock(Sock s) { closesocket(s); }
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int Sock;
static const Sock INVALID_SOCKET = -1;
static void FermerSock(Sock s) { close(s); }
#endif

#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKLogger/NkLog.h"
#include "NKMath/NkFunctions.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Text/NkTextRenderer.h"

#include "NKXR/NKXR.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace nkxr = nkentseu::xr;

static void ConfigureAppData(NkAppData &d) { d.appName = "Participant"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

using Horloge = std::chrono::steady_clock;

long long MsDepuis(Horloge::time_point t0) {
    return std::chrono::duration_cast<std::chrono::milliseconds>(Horloge::now() - t0).count();
}

// ---------------------------------------------------------------------------- le paquet
struct PoseReseau {  // 28 octets : trois flottants de position, quatre d'orientation
    float32 position[3];
    float32 orientation[4];  // x, y, z, w
};
struct Paquet {  // 92 octets : identifiant, numéro de trame, tête, main gauche, main droite
    uint32 identifiant;
    uint32 trame;
    PoseReseau tete, gauche, droite;
};
static_assert(sizeof(PoseReseau) == 28, "une pose fait 28 octets");
static_assert(sizeof(Paquet) == 92, "un paquet de personne fait 92 octets");

constexpr uint32 kPortBase = 7800;  // le participant n écoute sur 7800 + n
constexpr int kMaxParticipants = 16;
constexpr long long kCadenceDefaut = 20;      // vingt envois par seconde
constexpr float32 kBorneExtrapolationMs = 100.f;  // au-delà, une personne muette s'arrête
constexpr long long kSilenceMs = 2000;        // sans nouvelle depuis 2 s, on ne dessine plus la personne

// ---------------------------------------------------------------------------- rotations
struct Quat {
    float32 x, y, z, w;
};

NkVec3f Tourner(const Quat &q, const NkVec3f &v) {
    // v' = v + 2w (u x v) + 2 u x (u x v), avec u la partie vectorielle de q.
    const float32 tx = 2.f * (q.y * v.z - q.z * v.y);
    const float32 ty = 2.f * (q.z * v.x - q.x * v.z);
    const float32 tz = 2.f * (q.x * v.y - q.y * v.x);
    return NkVec3f(v.x + q.w * tx + (q.y * tz - q.z * ty), v.y + q.w * ty + (q.z * tx - q.x * tz),
                   v.z + q.w * tz + (q.x * ty - q.y * tx));
}

// L'orientation reçue du moteur est lue par ses trois axes (ce que le moteur sait faire : q * vecteur),
// puis la matrice de rotation [droite haut arriere] est convertie en quaternion.
Quat VersQuat(const NkVec3f &r, const NkVec3f &u, const NkVec3f &f) {
    const float32 tr = r.x + u.y + f.z;
    Quat q;
    if (tr > 0.f) {
        const float32 s = math::NkSqrt(tr + 1.f) * 2.f;
        q = { (u.z - f.y) / s, (f.x - r.z) / s, (r.y - u.x) / s, 0.25f * s };
    } else if (r.x > u.y && r.x > f.z) {
        const float32 s = math::NkSqrt(1.f + r.x - u.y - f.z) * 2.f;
        q = { 0.25f * s, (u.x + r.y) / s, (f.x + r.z) / s, (u.z - f.y) / s };
    } else if (u.y > f.z) {
        const float32 s = math::NkSqrt(1.f + u.y - r.x - f.z) * 2.f;
        q = { (u.x + r.y) / s, 0.25f * s, (f.y + u.z) / s, (f.x - r.z) / s };
    } else {
        const float32 s = math::NkSqrt(1.f + f.z - r.x - u.y) * 2.f;
        q = { (f.x + r.z) / s, (f.y + u.z) / s, 0.25f * s, (r.y - u.x) / s };
    }
    return q;
}

PoseReseau Empaqueter(const nkxr::NkXrPose &p) {
    const Quat q = VersQuat(p.orientation * NkVec3f(1.f, 0.f, 0.f), p.orientation * NkVec3f(0.f, 1.f, 0.f),
                            p.orientation * NkVec3f(0.f, 0.f, 1.f));
    PoseReseau r;
    r.position[0] = p.position.x;
    r.position[1] = p.position.y;
    r.position[2] = p.position.z;
    r.orientation[0] = q.x;
    r.orientation[1] = q.y;
    r.orientation[2] = q.z;
    r.orientation[3] = q.w;
    return r;
}

// --- DEBUT MATHS : interpolation et extrapolation (sans dépendance au moteur)
Quat OrientationDe(const PoseReseau &r) {
    return { r.orientation[0], r.orientation[1], r.orientation[2], r.orientation[3] };
}

// Interpolation sphérique, par le chemin le plus court.
Quat SlerpQuat(Quat a, Quat b, float32 t) {
    float32 d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    if (d < 0.f) {
        b = { -b.x, -b.y, -b.z, -b.w };
        d = -d;
    }
    float32 ka = 1.f - t;
    float32 kb = t;
    if (d < 0.9995f) {  // sinon les deux sont presque égaux : mélange linéaire puis normalisation
        const float32 theta = std::acos(d);
        const float32 s = std::sin(theta);
        ka = std::sin((1.f - t) * theta) / s;
        kb = std::sin(t * theta) / s;
    }
    Quat r = { ka * a.x + kb * b.x, ka * a.y + kb * b.y, ka * a.z + kb * b.z, ka * a.w + kb * b.w };
    const float32 n = std::sqrt(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w);
    return { r.x / n, r.y / n, r.z / n, r.w / n };
}

// La pose entre a et b : linéaire pour la position, sphérique pour l'orientation, en dosant par
// 'fraction' (0 = a, 1 = b). Au-delà de b, on prolonge la position avec la dernière vitesse
// (b - a) / intervalle pendant extraMs millisecondes.
PoseReseau MelangerPose(const PoseReseau &a, const PoseReseau &b, float32 fraction, float32 extraMs,
                        float32 intervalleMs) {
    PoseReseau r;
    for (int i = 0; i < 3; ++i) {
        const float32 vitesse = (b.position[i] - a.position[i]) / intervalleMs;  // par milliseconde
        r.position[i] = a.position[i] + (b.position[i] - a.position[i]) * fraction + vitesse * extraMs;
    }
    const Quat q = SlerpQuat(OrientationDe(a), OrientationDe(b), fraction);
    r.orientation[0] = q.x;
    r.orientation[1] = q.y;
    r.orientation[2] = q.z;
    r.orientation[3] = q.w;
    return r;
}

// Où en est-on : ecouleMs depuis l'arrivée du dernier paquet, intervalleMs entre les deux derniers.
// fraction : l'avancement entre l'avant-dernière et la dernière pose (0 à 1) ;
// extraMs : le temps d'extrapolation au-delà, borné à kBorneExtrapolationMs.
void Avancement(float32 ecouleMs, float32 intervalleMs, float32 &fraction, float32 &extraMs) {
    fraction = ecouleMs / intervalleMs;
    if (fraction < 0.f) {
        fraction = 0.f;
    }
    if (fraction > 1.f) {
        fraction = 1.f;
    }
    extraMs = ecouleMs - intervalleMs;
    if (extraMs < 0.f) {
        extraMs = 0.f;
    }
    if (extraMs > kBorneExtrapolationMs) {
        extraMs = kBorneExtrapolationMs;
    }
}
// --- FIN MATHS

// ---------------------------------------------------------------------------- le dessin
struct Panneau {  // la moitié de fenêtre d'un oeil, en pixels
    float32 x, y, l, h;
};
constexpr float32 kProche = 0.05f;

NkVec3f VersOeil(const nkxr::NkXrView &vue, const NkVec3f &monde) {
    return vue.orientation.Conjugate() * (monde - vue.position);
}

NkVec2f Projeter(const nkxr::NkXrView &vue, const Panneau &p, const NkVec3f &local) {
    const float32 tx = local.x / -local.z;
    const float32 ty = local.y / -local.z;
    const float32 gauche = math::NkTan(vue.fov.angleLeft);
    const float32 droite = math::NkTan(vue.fov.angleRight);
    const float32 haut = math::NkTan(vue.fov.angleUp);
    const float32 bas = math::NkTan(vue.fov.angleDown);
    const float32 u = (tx - gauche) / (droite - gauche);
    const float32 v = (haut - ty) / (haut - bas);
    return { p.x + u * p.l, p.y + v * p.h };
}

bool CouperAuPanneau(const Panneau &p, NkVec2f &a, NkVec2f &b) {  // Liang-Barsky
    const float32 dx = b.x - a.x;
    const float32 dy = b.y - a.y;
    const float32 pk[4] = { -dx, dx, -dy, dy };
    const float32 qk[4] = { a.x - p.x, p.x + p.l - a.x, a.y - p.y, p.y + p.h - a.y };
    float32 t0 = 0.f;
    float32 t1 = 1.f;
    for (int32 i = 0; i < 4; ++i) {
        if (pk[i] == 0.f) {
            if (qk[i] < 0.f) {
                return false;
            }
            continue;
        }
        const float32 t = qk[i] / pk[i];
        if (pk[i] < 0.f) {
            if (t > t1) {
                return false;
            }
            if (t > t0) {
                t0 = t;
            }
        } else {
            if (t < t0) {
                return false;
            }
            if (t < t1) {
                t1 = t;
            }
        }
    }
    const NkVec2f debut = { a.x + dx * t0, a.y + dy * t0 };
    b = { a.x + dx * t1, a.y + dy * t1 };
    a = debut;
    return true;
}

void Segment(NkRender2D *r2d, const nkxr::NkXrView &vue, const Panneau &p, const NkVec3f &a, const NkVec3f &b,
             const NkVec4f &couleur, float32 epaisseur) {
    NkVec3f la = VersOeil(vue, a);
    NkVec3f lb = VersOeil(vue, b);
    const bool aDevant = la.z <= -kProche;
    const bool bDevant = lb.z <= -kProche;
    if (!aDevant && !bDevant) {
        return;
    }
    if (!aDevant || !bDevant) {
        const float32 t = (-kProche - la.z) / (lb.z - la.z);
        const NkVec3f coupe = { la.x + (lb.x - la.x) * t, la.y + (lb.y - la.y) * t, -kProche };
        if (!aDevant) {
            la = coupe;
        } else {
            lb = coupe;
        }
    }
    NkVec2f ea = Projeter(vue, p, la);
    NkVec2f eb = Projeter(vue, p, lb);
    if (CouperAuPanneau(p, ea, eb)) {
        r2d->DrawLine(ea, eb, couleur, epaisseur);
    }
}

// Un cube orienté (une boîte) : centre, orientation, demi-dimensions locales.
// La face avant est celle de z local = -demiZ (le moteur regarde vers -Z). Si marque est vrai,
// on y trace une croix blanche et une flèche qui sort de la face : c'est le repère de regard.
void Boite(NkRender2D *r2d, const nkxr::NkXrView &vue, const Panneau &p, const NkVec3f &centre, const Quat &q,
           float32 hx, float32 hy, float32 hz, const NkVec4f &couleur, bool marque) {
    NkVec3f c[8];
    for (int32 i = 0; i < 8; ++i) {
        const float32 sx = (i & 1) != 0 ? 1.f : -1.f;
        const float32 sy = (i & 2) != 0 ? 1.f : -1.f;
        const float32 sz = (i & 4) != 0 ? 1.f : -1.f;
        c[i] = centre + Tourner(q, NkVec3f(sx * hx, sy * hy, sz * hz));
    }
    for (int32 i = 0; i < 8; ++i) {
        for (int32 bit = 1; bit <= 4; bit *= 2) {
            if ((i & bit) == 0) {
                Segment(r2d, vue, p, c[i], c[i | bit], couleur, 2.f);
            }
        }
    }
    if (marque) {
        const NkVec4f blanc = { 1.f, 1.f, 1.f, 1.f };
        Segment(r2d, vue, p, c[0], c[3], blanc, 3.f);  // la face avant : indices 0 à 3
        Segment(r2d, vue, p, c[1], c[2], blanc, 3.f);
        const NkVec3f devant = centre + Tourner(q, NkVec3f(0.f, 0.f, -hz));
        const NkVec3f bout = centre + Tourner(q, NkVec3f(0.f, 0.f, -hz - 0.35f));
        Segment(r2d, vue, p, devant, bout, blanc, 3.f);
    }
}

NkVec2f Point(float32 x, float32 y) { return { x, y }; }

NkVec3f PositionDe(const PoseReseau &r) { return NkVec3f(r.position[0], r.position[1], r.position[2]); }
const NkVec4f kCouleurs[6] = { { 0.95f, 0.60f, 0.20f, 1.f }, { 0.20f, 0.85f, 0.95f, 1.f },
                               { 0.40f, 0.90f, 0.30f, 1.f }, { 0.95f, 0.30f, 0.80f, 1.f },
                               { 0.95f, 0.90f, 0.25f, 1.f }, { 0.45f, 0.50f, 1.00f, 1.f } };

// Un participant : trois cubes (tête aplatie, deux mains allongées), dans la couleur de son identifiant.
void DessinerParticipant(NkRender2D *r2d, const nkxr::NkXrView &vue, const Panneau &p, const Paquet &q) {
    const NkVec4f couleur = kCouleurs[q.identifiant % 6];
    Boite(r2d, vue, p, PositionDe(q.tete), OrientationDe(q.tete), 0.12f, 0.07f, 0.10f, couleur, true);
    Boite(r2d, vue, p, PositionDe(q.gauche), OrientationDe(q.gauche), 0.04f, 0.03f, 0.10f, couleur, false);
    Boite(r2d, vue, p, PositionDe(q.droite), OrientationDe(q.droite), 0.04f, 0.03f, 0.10f, couleur, false);
}

void DessinerSalle(NkRender2D *r2d, const nkxr::NkXrView &vue, const Panneau &p) {
    r2d->FillRect({ p.x, p.y, p.l, p.h }, { 0.06f, 0.07f, 0.10f, 1.f });
    const NkVec4f grille = { 0.30f, 0.32f, 0.38f, 1.f };
    for (int32 i = -4; i <= 4; ++i) {
        const float32 k = (float32)i;
        Segment(r2d, vue, p, { k, 0.f, -6.f }, { k, 0.f, 2.f }, grille, 1.f);
        Segment(r2d, vue, p, { -4.f, 0.f, k - 2.f }, { 4.f, 0.f, k - 2.f }, grille, 1.f);
    }
}

// ---------------------------------------------------------------------------- arguments
uint64 LireNombre(const NkEntryState &state, const char *nom, uint64 defaut) {
    for (usize i = 0; i + 1 < state.args.Size(); ++i) {
        uint64 n = 0;
        if (state.args[i] == nom && state.args[i + 1].ToUInt64(n)) {
            return n;
        }
    }
    return defaut;
}

bool LireDrapeau(const NkEntryState &state, const char *nom) {
    for (usize i = 0; i < state.args.Size(); ++i) {
        if (state.args[i] == nom) {
            return true;
        }
    }
    return false;
}

nkxr::NkXrActionHandle CreerPose(nkxr::NkXrActionSet &jeu, const char *nom, nkxr::NkXrActionUsage usage) {
    nkxr::NkXrActionDesc d;
    d.name = nom;
    d.type = nkxr::NkXrActionType::NK_XR_ACTION_POSE;
    d.usage = usage;
    return jeu.CreateAction(d);
}

struct Distant {
    Paquet dernier;
    Paquet precedent;  // l'avant-dernier paquet appliqué, pour interpoler
    bool vu;
    bool deux;  // vrai quand on a reçu au moins deux paquets
    Horloge::time_point recu;
    Horloge::time_point recuPrecedent;
};

float32 Ms(Horloge::duration d) { return std::chrono::duration<float32, std::milli>(d).count(); }

// Ce qu'on dessine pour ce participant : la dernière pose reçue telle quelle (saccade), ou la pose
// interpolée entre les deux derniers paquets, prolongée au plus 100 ms. fraction sert au relevé.
Paquet PaquetAffiche(const Distant &d, bool interpolation, float32 &fraction) {
    fraction = 1.f;
    if (!interpolation || !d.deux) {
        return d.dernier;
    }
    float32 intervalle = Ms(d.recu - d.recuPrecedent);
    if (intervalle < 10.f) {
        intervalle = 10.f;
    }
    if (intervalle > 500.f) {
        intervalle = 500.f;
    }
    float32 extra = 0.f;
    Avancement(Ms(Horloge::now() - d.recu), intervalle, fraction, extra);
    Paquet r = d.dernier;
    r.tete = MelangerPose(d.precedent.tete, d.dernier.tete, fraction, extra, intervalle);
    r.gauche = MelangerPose(d.precedent.gauche, d.dernier.gauche, fraction, extra, intervalle);
    r.droite = MelangerPose(d.precedent.droite, d.dernier.droite, fraction, extra, intervalle);
    return r;
}

}  // namespace

int nkmain(const NkEntryState &state) {
    const uint64 imagesMax = LireNombre(state, "--images", 0);
    const uint32 moi = (uint32)LireNombre(state, "--moi", 1);
    const uint32 vers = (uint32)LireNombre(state, "--vers", moi == 1 ? 2 : 1);
    const bool echo = LireDrapeau(state, "--echo");
    const bool sansFiltre = LireDrapeau(state, "--sans-filtre");
    const bool interpolation = !LireDrapeau(state, "--sans-interpolation");
    const bool trace = LireDrapeau(state, "--trace");
    const bool balade = LireDrapeau(state, "--balade");
    const bool releve = LireDrapeau(state, "--releve");
    long long cadence = (long long)LireNombre(state, "--cadence", (uint64)kCadenceDefaut);
    if (cadence < 1) {
        cadence = 1;
    }
    if (cadence > 72) {
        cadence = 72;
    }
    const long long intervalleEnvoiMs = 1000 / cadence;
    if (moi == 0 || moi >= (uint32)kMaxParticipants || vers == 0 || vers >= (uint32)kMaxParticipants) {
        logger.Errorf("[PARTICIPANT] --moi et --vers doivent valoir de 1 a 15\n");
        return 1;
    }

    // Réseau : un socket UDP non bloquant, sur le port 7800 + moi.
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        logger.Errorf("[PARTICIPANT] Winsock indisponible\n");
        return 1;
    }
#endif
    Sock sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == INVALID_SOCKET) {
        logger.Errorf("[PARTICIPANT] socket impossible\n");
        return 1;
    }
    // Pas de SO_REUSEADDR : sous Windows il laisse deux programmes lire le meme port, et un ancien
    // participant oublie volerait les paquets du nouveau. Sans lui, bind() echoue si le port est pris.
    sockaddr_in local;
    std::memset(&local, 0, sizeof(local));
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    local.sin_port = htons((unsigned short)(kPortBase + moi));
    if (bind(sock, (sockaddr *)&local, sizeof(local)) != 0) {
        logger.Errorf("[PARTICIPANT] le port %u est deja pris (deux participants avec le meme --moi ?)\n",
                      (unsigned)(kPortBase + moi));
        return 1;
    }
#ifdef _WIN32
    u_long nonBloquant = 1;
    ioctlsocket(sock, FIONBIO, &nonBloquant);
#else
    fcntl(sock, F_SETFL, fcntl(sock, F_GETFL, 0) | O_NONBLOCK);
#endif
    sockaddr_in autre;  // la destination : l'autre participant
    std::memset(&autre, 0, sizeof(autre));
    autre.sin_family = AF_INET;
    autre.sin_port = htons((unsigned short)(kPortBase + vers));
    inet_pton(AF_INET, "127.0.0.1", &autre.sin_addr);
    for (usize i = 0; i + 1 < state.args.Size(); ++i) {
        if (state.args[i] == "--adresse") {
            // L'adresse de l'autre ordinateur, si ce n'est pas celui-ci.
            char adresse[64] = { 0 };
            std::snprintf(adresse, sizeof(adresse), "%s", state.args[i + 1].CStr());
            inet_pton(AF_INET, adresse, &autre.sin_addr);
        }
    }
    sockaddr_in moiMeme = local;  // pour --echo : on s'envoie aussi ses propres paquets
    inet_pton(AF_INET, "127.0.0.1", &moiMeme.sin_addr);

    NkWindowConfig cfg;
    cfg.title = "Participant (simulateur NKXR)";
    cfg.width = 900;  // deux participants côte à côte tiennent sur un écran de 1920 pixels
    cfg.height = 450;
    cfg.centered = true;
    cfg.vsync = true;
    NkWindow fenetre(cfg);
    if (!fenetre.IsValid()) {
        logger.Errorf("[PARTICIPANT] la fenetre n'a pas pu s'ouvrir\n");
        return 1;
    }
    nkxr::NkXrSessionDesc xd;
    xd.window = &fenetre;
    nkxr::NkXrApplyEnvOverrides(xd);
    nkxr::NkXrSession *session = nkxr::NkXrSession::Create(xd);
    if (session == nullptr) {
        logger.Errorf("[PARTICIPANT] la session XR a ete refusee\n");
        return 2;
    }
    nkxr::NkXrActionSet jeu;
    const auto hDroite = CreerPose(jeu, "paume-droite", nkxr::NkXrActionUsage::NK_XR_USAGE_GRIP_POSE);
    const auto hGauche = CreerPose(jeu, "paume-gauche", nkxr::NkXrActionUsage::NK_XR_USAGE_GRIP_POSE_LEFT);
    session->AttachActionSet(jeu);

    NkDeviceInitInfo devInit{};
    devInit.surface = fenetre.GetSurfaceDesc();
    devInit.width = fenetre.GetSize().x;
    devInit.height = fenetre.GetSize().y;
    NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInit);
    if (device == nullptr) {
        logger.Errorf("[PARTICIPANT] aucune API graphique disponible\n");
        nkxr::NkXrSession::Destroy(session);
        return 3;
    }
    NkRenderer *rEcran =
        NkRenderer::Create(device, NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height));
    if (rEcran == nullptr || !rEcran->Initialize()) {
        logger.Errorf("[PARTICIPANT] le renderer n'a pas pu s'initialiser\n");
        nkxr::NkXrSession::Destroy(session);
        NkDeviceFactory::Destroy(device);
        return 4;
    }
    logger.Infof("[PARTICIPANT] je suis le %u, j'ecoute sur le port %u, j'envoie au %u (port %u)%s%s\n",
                 (unsigned)moi, (unsigned)(kPortBase + moi), (unsigned)vers, (unsigned)(kPortBase + vers),
                 echo ? ", echo vers moi-meme" : "", sansFiltre ? ", SANS filtre de mon identifiant" : "");

    const float32 demi = (float32)devInit.width * 0.5f;
    const Panneau panneaux[nkxr::NK_XR_EYE_COUNT] = { { 0.f, 0.f, demi, (float32)devInit.height },
                                                      { demi, 0.f, demi, (float32)devInit.height } };
    nkxr::NkXrView vues[nkxr::NK_XR_EYE_COUNT];
    Distant distants[kMaxParticipants];
    for (int i = 0; i < kMaxParticipants; ++i) {
        distants[i].vu = false;
        distants[i].deux = false;
    }
    const nkxr::NkXrSpace scene(nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE);
    uint64 image = 0;
    uint32 trame = 0;
    uint64 envoyes = 0;
    uint64 recus = 0;
    uint64 demoi = 0;
    uint64 jetes = 0;
    uint64 octets = 0;  // octets réellement envoyés (valeur de retour de sendto)
    NkVec3f traceMain[120];  // les dernières positions affichées de la main droite de l'autre
    int nTrace = 0;
    int iTrace = 0;
    std::FILE *fichierReleve = releve ? std::fopen("interpolation.txt", "w") : nullptr;
    int lignesReleve = 0;
    long long dernierEnvoi = -1000000;
    const Horloge::time_point debut = Horloge::now();
    bool tourne = true;
    while (tourne && fenetre.IsOpen()) {
        NkEvent *ev = nullptr;
        while (NkEvents().PollEvent(ev)) {
            if (ev->As<NkWindowCloseEvent>() != nullptr) {
                tourne = false;
            }
        }
        nkxr::NkXrEvent xe;
        while (session->PollEvent(xe)) {
            if (xe.type == nkxr::NkXrEventType::NK_XR_EVENT_STATE_CHANGED &&
                xe.state == nkxr::NkXrSessionState::NK_XR_STATE_READY) {
                session->Begin();
            }
        }
        if (!tourne) {
            break;
        }

        // 1. Recevoir tout ce qui est arrivé, sans jamais attendre.
        for (;;) {
            Paquet recu;
            const int n = (int)recvfrom(sock, (char *)&recu, sizeof(recu), 0, nullptr, nullptr);
            if (n != (int)sizeof(Paquet)) {
                break;
            }
            ++recus;
            if (!sansFiltre && recu.identifiant == moi) {  // mon propre paquet : on l'ignore, avant tout le reste
                ++demoi;
                continue;
            }
            if (recu.identifiant == 0 || recu.identifiant >= (uint32)kMaxParticipants) {
                continue;
            }
            Distant &d = distants[recu.identifiant];
            if (d.vu && recu.trame <= d.dernier.trame) {  // plus ancien que le dernier appliqué : on jette
                ++jetes;
                continue;
            }
            if (d.vu) {
                d.precedent = d.dernier;
                d.recuPrecedent = d.recu;
                d.deux = true;
            }
            d.dernier = recu;
            d.vu = true;
            d.recu = Horloge::now();
        }

        // 2. Ma pose : la tête (milieu des deux yeux) et les deux mains, puis l'envoi à vingt hertz.
        bool vuesOk = false;
        nkxr::NkXrFrameState fs;
        const bool xrImage = session->WaitFrame(fs);
        if (xrImage) {
            session->BeginFrame();
            session->SyncActions();
            vuesOk = session->LocateViews(scene, fs.predictedDisplayTime, vues);
            if (vuesOk && MsDepuis(debut) - dernierEnvoi >= intervalleEnvoiMs) {
                nkxr::NkXrPose tete;
                tete.position = (vues[0].position + vues[1].position) * 0.5f;
                tete.orientation = vues[0].orientation;
                nkxr::NkXrPose gauche = tete;
                nkxr::NkXrPose droite = tete;
                session->LocateActionPose(hGauche, scene, fs.predictedDisplayTime, gauche);
                session->LocateActionPose(hDroite, scene, fs.predictedDisplayTime, droite);
                if (balade) {  // MOUVEMENT SCRIPTÉ : va-et-vient de 80 cm en 3 s de la main droite
                    droite.position.x += 0.4f * std::sin(6.2831853f * (float32)MsDepuis(debut) / 3000.f);
                }
                Paquet p;
                p.identifiant = moi;
                p.trame = ++trame;
                p.tete = Empaqueter(tete);
                p.gauche = Empaqueter(gauche);
                p.droite = Empaqueter(droite);
                const int partis = (int)sendto(sock, (const char *)&p, sizeof(p), 0, (sockaddr *)&autre, sizeof(autre));
                if (partis > 0) {
                    octets += (uint64)partis;
                }
                ++envoyes;
                if (echo) {
                    sendto(sock, (const char *)&p, sizeof(p), 0, (sockaddr *)&moiMeme, sizeof(moiMeme));
                }
                dernierEnvoi = MsDepuis(debut);
            }
        }

        // 3. Dessiner : la salle, puis chaque participant distant vu récemment.
        Paquet affiches[kMaxParticipants];
        bool visible[kMaxParticipants];
        float32 fractionVers = 1.f;
        for (int i = 0; i < kMaxParticipants; ++i) {
            visible[i] = distants[i].vu && MsDepuis(distants[i].recu) < kSilenceMs;
            if (visible[i]) {
                float32 f = 1.f;
                affiches[i] = PaquetAffiche(distants[i], interpolation, f);
                if (i == (int)vers) {
                    fractionVers = f;
                }
            }
        }
        if (visible[vers]) {
            traceMain[iTrace] = PositionDe(affiches[vers].droite);
            iTrace = (iTrace + 1) % 120;
            if (nTrace < 120) {
                ++nTrace;
            }
            if (fichierReleve != nullptr && lignesReleve < 24 && distants[vers].deux) {
                std::fprintf(fichierReleve, "image : %d, fraction : %d, position : %d\n", lignesReleve,
                             (int)std::lround(fractionVers * 1000.f),
                             (int)std::lround(affiches[vers].droite.position[0] * 1000.f));
                ++lignesReleve;
            }
        }
        if (rEcran->BeginFrame()) {
            if (auto *r2d = rEcran->GetRender2D()) {
                NkTextRenderer *texte = rEcran->GetTextRenderer();
                for (uint32 oeil = 0; oeil < nkxr::NK_XR_EYE_COUNT; ++oeil) {
                    if (!vuesOk) {
                        r2d->FillRect({ panneaux[oeil].x, panneaux[oeil].y, panneaux[oeil].l, panneaux[oeil].h },
                                      { 0.2f, 0.05f, 0.05f, 1.f });
                        continue;
                    }
                    DessinerSalle(r2d, vues[oeil], panneaux[oeil]);
                    for (int i = 0; i < kMaxParticipants; ++i) {
                        if (visible[i]) {
                            DessinerParticipant(r2d, vues[oeil], panneaux[oeil], affiches[i]);
                        }
                    }
                    if (trace) {  // une petite croix blanche à chaque position réellement affichée
                        const NkVec4f blanc = { 1.f, 1.f, 1.f, 1.f };
                        for (int k = 0; k < nTrace; ++k) {
                            const NkVec3f c = traceMain[k];
                            Segment(r2d, vues[oeil], panneaux[oeil], c + NkVec3f(-0.02f, 0.f, 0.f),
                                    c + NkVec3f(0.02f, 0.f, 0.f), blanc, 1.f);
                            Segment(r2d, vues[oeil], panneaux[oeil], c + NkVec3f(0.f, -0.02f, 0.f),
                                    c + NkVec3f(0.f, 0.02f, 0.f), blanc, 1.f);
                        }
                    }
                    r2d->DrawRect({ panneaux[oeil].x, panneaux[oeil].y, panneaux[oeil].l, panneaux[oeil].h },
                                  { 0.5f, 0.5f, 0.55f, 1.f }, 1.f);
                }
                if (texte != nullptr) {  // le bandeau, dans la moitié gauche
                    const NkFontHandle police = texte->GetDefaultFont();
                    char ligne[160];
                    std::snprintf(ligne, sizeof(ligne), "je suis le %u -> vers le %u | filtre de mon id : %s",
                                  (unsigned)moi, (unsigned)vers, sansFiltre ? "NON" : "oui");
                    texte->DrawText(Point(8.f, 20.f), ligne, police, 14.f, 0xFFFFFFFF);
                    std::snprintf(ligne, sizeof(ligne), "envoyes %llu | recus %llu | de moi %llu | jetes %llu",
                                  (unsigned long long)envoyes, (unsigned long long)recus,
                                  (unsigned long long)demoi, (unsigned long long)jetes);
                    texte->DrawText(Point(8.f, 38.f), ligne, police, 14.f, 0xFFFFFFFF);
                    std::snprintf(ligne, sizeof(ligne), "ma trame %u | derniere trame de l'autre %u", (unsigned)trame,
                                  (unsigned)(distants[vers].vu ? distants[vers].dernier.trame : 0));
                    texte->DrawText(Point(8.f, 56.f), ligne, police, 14.f, 0xFFFFFFFF);
                    std::snprintf(ligne, sizeof(ligne), "interpolation : %s | envoi : %lld Hz | trace : %s",
                                  interpolation ? "OUI" : "NON", cadence, trace ? "oui" : "non");
                    texte->DrawText(Point(8.f, 74.f), ligne, police, 14.f, 0xFFFFFFFF);
                }
            }
            rEcran->Present();
            rEcran->EndFrame();
        }
        if (xrImage) {
            nkxr::NkXrFrameEndInfo fe;
            fe.displayTime = fs.predictedDisplayTime;
            session->EndFrame(fe);
        }
        ++image;
        if (imagesMax != 0 && image >= imagesMax) {
            tourne = false;
        }
    }

    const double secondes = (double)MsDepuis(debut) / 1000.0;
    logger.Infof("[PARTICIPANT] %llu images ; envoyes %llu, recus %llu, de moi (ignores) %llu, jetes (trop anciens) %llu\n",
                 (unsigned long long)image, (unsigned long long)envoyes, (unsigned long long)recus,
                 (unsigned long long)demoi, (unsigned long long)jetes);
    logger.Infof("[PARTICIPANT] octets reellement envoyes : %llu en %.1f s, soit %.0f octets par seconde (%.1f octets par paquet)\n",
                 (unsigned long long)octets, secondes, secondes > 0.0 ? (double)octets / secondes : 0.0,
                 envoyes > 0 ? (double)octets / (double)envoyes : 0.0);
    if (fichierReleve != nullptr) {
        std::fclose(fichierReleve);
    }
    nkxr::NkXrSession::Destroy(session);
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    FermerSock(sock);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
