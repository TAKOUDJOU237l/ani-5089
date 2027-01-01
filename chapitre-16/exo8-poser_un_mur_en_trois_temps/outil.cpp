// outil.cpp : l'outil de pose de mur, en trois temps, avec apercu et aimantation.   *** SIMULATION ***
//
// Le kit n'a pas de module d'actions XR : le "viseur" et les deux boutons sont un
// SCRIPT (voir Viser). Le reste est la vraie logique de l'outil :
//   1. viser            : rien n'est engage, on suit le viseur
//   2. appuyer et tenir : le premier coin est pris (front du bouton), aimante
//   3. deplacer, relacher : pendant qu'on tient, un FANTOME suit le viseur ;
//                           au relachement (front descendant) le mur est cree
//
// Le fantome est dessine, jamais range dans les donnees : tant que le bouton est
// tenu, ni la liste des elements ni l'historique ne bougent. Une seule commande
// entre dans l'historique, au relachement.
//
// Aimantation : pas de 10 cm sur LES DEUX coins. On la coupe en tenant le second
// bouton (simule ici par OUTIL_SANS_AIMANT=1 : le bouton est tenu pendant tout le geste).
// Une petite grille au sol (pas de 10 cm) n'est montree que pendant la construction.
//
// Captures : apercu.png a l'image 50 (geste en cours), pose.png a l'image 100 (mur pose).
// Avec OUTIL_SANS_AIMANT=1 elles s'appellent apercu-libre.png et pose-libre.png.
//
// Compilation sans moteur (logique seule) : clang++ -std=c++17 -Wall -DSANS_MOTEUR outil.cpp -o outil
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace outil {

const int kPasAimant = 10;   // centimetres

// Les trois champs d'une action booleenne, comme au chapitre sur la saisie.
struct EtatAction {
    bool courant = false;   // vrai a cette image
    bool change = false;    // courant a bascule depuis l'image precedente
    bool actif = false;     // une source est liee
};

class ActionBool {
public:
    void Synchroniser(bool presse, bool lie) {
        EtatAction suivant;
        suivant.actif = lie;
        suivant.courant = lie ? presse : false;
        suivant.change = suivant.courant != mEtat.courant;   // calcule sur courant
        mEtat = suivant;
    }
    const EtatAction& Etat() const {
        return mEtat;
    }
private:
    EtatAction mEtat;
};

// Un element du monde : des nombres, un identifiant stable, jamais de pointeur.
struct Element {
    uint32_t id = 0;
    int ax = 0;   // centimetres
    int az = 0;
    int bx = 0;
    int bz = 0;
};

// Le fantome n'est PAS un element : pas d'identifiant, pas dans la liste.
struct Fantome {
    bool visible = false;
    int ax = 0;
    int az = 0;
    int bx = 0;
    int bz = 0;
};

// Arrondit un point (metres) au pas d'aimantation le plus proche, en centimetres.
int Aimanter(float metres, bool actif) {
    int cm = (int)std::lround(metres * 100.0f);
    if (!actif) {
        return cm;
    }
    return (int)std::floor((float)cm / (float)kPasAimant + 0.5f) * kPasAimant;
}

struct Outil {
    enum class Etat { Vise, Tient };

    Etat etat = Etat::Vise;
    Fantome fantome;
    std::vector<Element> elements;      // les DONNEES
    std::vector<uint32_t> faites;       // l'historique : un identifiant par commande
    uint32_t prochainId = 1;
    int departX = 0;
    int departZ = 0;
    bool aimantActif = true;

    // Une image : bouton principal, bouton d'aimantation, point vise (metres).
    void Avancer(const EtatAction& bouton, const EtatAction& coupeAimant, float visX,
                 float visZ) {
        // tenir le second bouton coupe l'aimantation, pour les DEUX coins
        aimantActif = !coupeAimant.courant;
        int x = Aimanter(visX, aimantActif);
        int z = Aimanter(visZ, aimantActif);

        const bool front = bouton.courant && bouton.change;
        const bool relachement = bouton.actif && !bouton.courant && bouton.change;

        if (etat == Etat::Vise) {
            fantome.visible = false;
            if (front) {                       // temps 2 : premier coin
                departX = x;
                departZ = z;
                etat = Etat::Tient;
            }
        }
        if (etat == Etat::Tient) {
            if (bouton.courant) {              // temps 3 : le fantome suit, rien d'autre
                fantome.visible = true;
                fantome.ax = departX;
                fantome.az = departZ;
                fantome.bx = x;
                fantome.bz = z;
            } else if (relachement) {          // le second coin : le mur existe enfin
                Poser(x, z);
                fantome.visible = false;
                etat = Etat::Vise;
            }
        }
    }

    // La seule ecriture dans les donnees et dans l'historique.
    void Poser(int x, int z) {
        if (x == departX && z == departZ) {
            return;                            // un mur de longueur nulle n'est pas un mur
        }
        Element e;
        e.id = prochainId;
        prochainId++;
        e.ax = departX;
        e.az = departZ;
        e.bx = x;
        e.bz = z;
        elements.push_back(e);
        faites.push_back(e.id);
    }
};

// Le script : bouton principal presse aux images 20 a 79, le viseur glisse de
// (-1.04, -0.52) a (0.73, 0.38) entre les images 20 et 70.
void Viser(int image, bool coupe, bool& principal, bool& second, float& x, float& z) {
    principal = image >= 20 && image <= 79;
    second = coupe;
    float u = (float)(image - 20) / 50.0f;
    if (u < 0.0f) {
        u = 0.0f;
    }
    if (u > 1.0f) {
        u = 1.0f;
    }
    x = -1.04f + (0.73f + 1.04f) * u;
    z = -0.52f + (0.38f + 0.52f) * u;
}

}  // namespace outil

#ifndef SANS_MOTEUR
#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace nkentseu;
using namespace nkentseu::renderer;

static void ConfigureAppData(NkAppData &d) { d.appName = "SimXR"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

	// ── Les dimensions de la salle, en un seul endroit ────────────────────
	// Elles sont ici, nommées, et pas semées dans le code : au chapitre 21 on
	// les lira depuis un fichier, et ce sont ces noms-là qui deviendront des
	// champs.
	const float32 kPiece = 4.00f;	  // côté intérieur du sol
	const float32 kPlafond = 2.50f;	  // hauteur sous plafond
	const float32 kMur = 0.10f;		  // épaisseur d'un mur
	const float32 kPorteL = 0.90f;	  // porte : largeur
	const float32 kPorteH = 2.00f;	  //         hauteur
	const float32 kFenL = 1.20f;	  // fenêtre : largeur
	const float32 kFenH = 1.00f;	  //           hauteur
	const float32 kFenY = 1.40f;	  //           hauteur de son centre
	const float32 kTableL = 1.20f;	  // table : longueur
	const float32 kTableP = 0.80f;	  //         profondeur
	const float32 kTableH = 0.75f;	  //         hauteur du plateau
	const float32 kYeux = 1.70f;	  // hauteur des yeux, debout

	const float32 kDemi = kPiece * 0.5f;

	// Un pavé posé dans la salle. `centre` est le centre géométrique, `taille`
	// les trois dimensions en mètres : on ne manipule jamais autre chose.
	void Pave(NkRender3D *r3d, NkMeshSystem *meshes, const NkVec3f &centre,
			  const NkVec3f &taille, const NkVec3f &teinte, float32 rugosite = 1.f) {
		NkDrawCall3D dc;
		dc.mesh = meshes->GetCube();
		dc.transform = NkMat4f::Translate(centre) * NkMat4f::Scale(taille);
		dc.aabb = { { centre.x - taille.x * 0.5f, centre.y - taille.y * 0.5f,
					  centre.z - taille.z * 0.5f },
					{ centre.x + taille.x * 0.5f, centre.y + taille.y * 0.5f,
					  centre.z + taille.z * 0.5f } };
		dc.tint = teinte;
		dc.metallic = 0.f;
		dc.roughness = rugosite;
		r3d->Submit(dc);
	}

	void SoumettreLaSalle(NkRender3D *r3d, NkMeshSystem *meshes) {
		const NkVec3f grisMur = { 0.72f, 0.70f, 0.66f };
		const NkVec3f grisSol = { 0.38f, 0.36f, 0.34f };
		const NkVec3f bois = { 0.55f, 0.38f, 0.22f };
		const NkVec3f vitre = { 0.75f, 0.85f, 0.92f };

		{ // le sol : le plan est unitaire, une échelle S donne un côté S
			NkDrawCall3D dc;
			dc.mesh = meshes->GetPlane();
			dc.transform = NkMat4f::Scale({ kPiece, 1.f, kPiece });
			dc.aabb = { { -kDemi, 0.f, -kDemi }, { kDemi, 0.f, kDemi } };
			dc.castShadow = false;
			dc.tint = grisSol;
			dc.metallic = 0.f;
			dc.roughness = 1.f;
			r3d->Submit(dc);
		}

		const float32 yMur = kPlafond * 0.5f;
		const float32 bord = kDemi + kMur * 0.5f;

		// Quatre murs. La porte est dans celui du fond, les fenêtres à gauche.
		Pave(r3d, meshes, { 0.f, yMur, -bord }, { kPiece, kPlafond, kMur }, grisMur);
		Pave(r3d, meshes, { 0.f, yMur, bord }, { kPiece, kPlafond, kMur }, grisMur);
		Pave(r3d, meshes, { -bord, yMur, 0.f }, { kMur, kPlafond, kPiece }, grisMur);
		Pave(r3d, meshes, { bord, yMur, 0.f }, { kMur, kPlafond, kPiece }, grisMur);

		// Le plafond. On l'oublie toujours, et le trou ne se voit qu'en levant
		// les yeux, c'est-à-dire le jour de la démonstration.
		Pave(r3d, meshes, { 0.f, kPlafond + kMur * 0.5f, 0.f },
			 { kPiece, kMur, kPiece }, grisMur);

		// La porte, fermée jusqu'au chapitre 17 : un panneau plaqué contre le
		// mur du fond, décalé pour ne pas se battre avec lui en profondeur.
		Pave(r3d, meshes, { -0.70f, kPorteH * 0.5f, -kDemi + 0.02f },
			 { kPorteL, kPorteH, 0.04f }, bois, 0.6f);

		// Deux fenêtres sur le mur de gauche, pour qu'il y ait un dehors.
		Pave(r3d, meshes, { -kDemi + 0.02f, kFenY, -0.90f },
			 { 0.04f, kFenH, kFenL }, vitre, 0.15f);
		Pave(r3d, meshes, { -kDemi + 0.02f, kFenY, 0.90f },
			 { 0.04f, kFenH, kFenL }, vitre, 0.15f);

		// La table : un plateau et quatre pieds. Le chapitre 12 y posera un
		// objet, le 21 la déplacera.
		const float32 tx = 0.60f, tz = 0.70f;
		const float32 ep = 0.05f;
		Pave(r3d, meshes, { tx, kTableH - ep * 0.5f, tz },
			 { kTableL, ep, kTableP }, bois, 0.5f);

		const float32 pied = 0.06f;
		const float32 hp = kTableH - ep;
		for (int i = 0; i < 4; ++i) {
			const float32 dx = ((i & 1) ? 1.f : -1.f) * (kTableL * 0.5f - pied);
			const float32 dz = ((i & 2) ? 1.f : -1.f) * (kTableP * 0.5f - pied);
			Pave(r3d, meshes, { tx + dx, hp * 0.5f, tz + dz },
				 { pied, hp, pied }, bois, 0.6f);
		}

		// Le repère d'un mètre du chapitre 9 : un cube d'un mètre de côté,
		// posé au sol, contre lequel on juge l'échelle de tout le reste.
		Pave(r3d, meshes, { -1.10f, 0.50f, 1.20f }, { 1.f, 1.f, 1.f },
			 { 0.85f, 0.80f, 0.30f }, 0.8f);
	}

	uint64 EnvU64(const char *nom, uint64 defaut) {
		const char *t = getenv(nom);
		if (t == nullptr || *t == '\0') return defaut;
		return (uint64)strtoull(t, nullptr, 10);
	}

} // namespace

namespace {

// Un segment epais dessine avec des cubes (pas de rotation a gerer).
void Segment(NkRender3D *r3d, NkMeshSystem *meshes, int ax, int az, int bx, int bz,
			 float32 hauteur, const NkVec3f &teinte) {
	const float32 x0 = ax / 100.f, z0 = az / 100.f, x1 = bx / 100.f, z1 = bz / 100.f;
	const float32 dx = x1 - x0, dz = z1 - z0;
	const float32 longueur = std::sqrt(dx * dx + dz * dz);
	int n = (int)(longueur / 0.05f);
	if (n < 1) n = 1;
	for (int i = 0; i <= n; ++i) {
		const float32 t = (float32)i / (float32)n;
		Pave(r3d, meshes, { x0 + dx * t, hauteur * 0.5f, z0 + dz * t }, { 0.10f, hauteur, 0.10f }, teinte);
	}
}

// La petite grille au sol : pas de 10 cm, 1,2 m de cote, centree sur (cx, cz) cm.
void GrilleAuSol(NkRender3D *r3d, NkMeshSystem *meshes, int cx, int cz) {
	const NkVec3f clair = { 0.92f, 0.92f, 0.92f };
	for (int i = -6; i <= 6; ++i) {
		Pave(r3d, meshes, { cx / 100.f + i * 0.10f, 0.004f, cz / 100.f }, { 0.006f, 0.004f, 1.20f }, clair);
		Pave(r3d, meshes, { cx / 100.f, 0.004f, cz / 100.f + i * 0.10f }, { 1.20f, 0.004f, 0.006f }, clair);
	}
}

} // namespace

int nkmain(const NkEntryState &state) {
	(void)state;

	NkWindowConfig cfg;
	cfg.title = "Simulation XR";
	cfg.width = 1280;
	cfg.height = 720;
	cfg.centered = true;
	cfg.vsync = true;

	NkWindow fenetre(cfg);
	if (!fenetre.IsValid()) { std::printf("[Sim] la fenetre n'a pas pu s'ouvrir\n"); return 1; }

	NkDeviceInitInfo devInit{};
	devInit.surface = fenetre.GetSurfaceDesc();
	devInit.width = fenetre.GetSize().x;
	devInit.height = fenetre.GetSize().y;
	NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInit);
	if (device == nullptr) { std::printf("[Sim] aucune API graphique\n"); return 1; }

	NkRendererConfig cfgEcran = NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height);
	NkRenderer *rEcran = NkRenderer::Create(device, cfgEcran);
	if (rEcran == nullptr || !rEcran->Initialize()) { std::printf("[Sim] renderer ecran KO\n"); return 1; }

	const uint32 L = 640, H = 360;
	NkOffscreenDesc od;
	od.width = L; od.height = H; od.hasDepth = true; od.hdr = false;
	od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
	od.readable = true; od.readback = true; od.name = "Sim_Cible";
	NkOffscreenTarget *cible = rEcran->CreateOffscreen(od);
	if (cible == nullptr) { std::printf("[Sim] cible refusee\n"); return 1; }

	NkRendererConfig cfgSalle = NkRendererConfig::ForGame(devInit.api, devInit.width, devInit.height);
	cfgSalle.Disable(NK_SS_RENDER2D);
	cfgSalle.Disable(NK_SS_TEXT);
	cfgSalle.Disable(NK_SS_OVERLAY);
	cfgSalle.Enable(NK_SS_OFFSCREEN);
	NkRenderer *renderer = NkRenderer::Create(device, cfgSalle);
	if (renderer == nullptr || !renderer->Initialize()) { std::printf("[Sim] renderer salle KO\n"); return 1; }
	renderer->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(cible->GetColorResult()));
	renderer->SetRenderSizeOverride(L, H);

	const bool libre = EnvU64("OUTIL_SANS_AIMANT", 0) != 0;
	std::printf("[Sim] SIMULATION : viseur et boutons sont un script. Aimantation : %s\n", libre ? "COUPEE (bouton tenu)" : "active");
	std::FILE *journal = std::fopen(libre ? "journal-outil-libre.txt" : "journal-outil.txt", "wb");

	outil::Outil moi;
	outil::ActionBool principal;
	outil::ActionBool coupeAimant;
	const int imageFin = 110;
	uint64 image = 0;
	bool tourne = true;
	while (tourne && fenetre.IsOpen()) {
		NkEvent *ev = nullptr;
		while (NkEvents().PollEvent(ev)) {
			if (ev->As<NkWindowCloseEvent>() != nullptr) tourne = false;
		}
		if (!tourne) break;

		// la logique avance d'UNE image, puis on dessine ce qu'elle a decide
		bool p = false, s = false;
		float visX = 0.f, visZ = 0.f;
		outil::Viser((int)image + 1, libre, p, s, visX, visZ);
		principal.Synchroniser(p, true);
		coupeAimant.Synchroniser(s, true);
		moi.Avancer(principal.Etat(), coupeAimant.Etat(), visX, visZ);

		if (rEcran->BeginFrame()) {
			NkICommandBuffer *cmd = rEcran->GetCmd();
			NkRender3D *r3d = renderer->GetRender3D();
			renderer->FlushGraphRebuilds();
			r3d->ResetFrame();
			if (auto *mc = renderer->GetMaterialCollection()) mc->Upload();

			NkCamera3DData cd;
			cd.position = { 0.00f, 2.30f, 1.95f };
			cd.target = { 0.00f, 0.00f, -0.15f };
			cd.up = { 0.f, 1.f, 0.f };
			cd.fovY = 70.f;
			cd.aspect = (float32)L / (float32)H;
			cd.nearPlane = 0.05f;
			cd.farPlane = 100.f;

			NkSceneContext sctx;
			sctx.camera = NkCamera3D(cd);
			sctx.time = (float32)image / 60.f;
			r3d->SetIBLStrength(0.35f);
			NkLightDesc soleil;
			soleil.type = NkLightType::NK_DIRECTIONAL;
			soleil.direction = { -0.5f, -1.f, -0.35f };
			soleil.color = { 1.f, 0.96f, 0.88f };
			soleil.intensity = 3.f;
			soleil.castShadow = false;
			sctx.lights.PushBack(soleil);

			r3d->BeginScene(sctx);
			SoumettreLaSalle(r3d, renderer->GetMeshSystem());
			NkMeshSystem *ms = renderer->GetMeshSystem();
			// les murs : ce sont les DONNEES
			for (const outil::Element &e : moi.elements) {
				Segment(r3d, ms, e.ax, e.az, e.bx, e.bz, 1.00f, { 0.35f, 0.55f, 0.85f });
			}
			// le fantome (orange) et la grille : seulement pendant la construction
			if (moi.fantome.visible) {
				GrilleAuSol(r3d, ms, moi.fantome.bx, moi.fantome.bz);
				Segment(r3d, ms, moi.fantome.ax, moi.fantome.az, moi.fantome.bx, moi.fantome.bz,
						1.00f, { 1.00f, 0.60f, 0.10f });
			}
			// le point vise, brut (rouge) : on voit l'ecart avec le coin aimante
			Pave(r3d, ms, { visX, 0.03f, visZ }, { 0.05f, 0.05f, 0.05f }, { 0.90f, 0.10f, 0.10f });

			if (auto *graph = renderer->GetRenderGraph()) graph->Execute(cmd);
			if (auto *r2d = rEcran->GetRender2D()) {
				r2d->DrawImage(cible->GetColorResult(), { 0.f, 0.f, (float32)devInit.width, (float32)devInit.height });
			}
			rEcran->Present();
			rEcran->EndFrame();
		}
		++image;

		if (journal != nullptr) {
			std::fprintf(journal, "image : %llu, elements : %d, fantome : %d, faites : %d, aimant : %d\n",
						 (unsigned long long)image, (int)moi.elements.size(), moi.fantome.visible ? 1 : 0,
						 (int)moi.faites.size(), moi.aimantActif ? 1 : 0);
			std::fflush(journal);
		}
		if (image == 50) {
			const char *nom = libre ? "apercu-libre.png" : "apercu.png";
			std::printf("[Sim] capture image 50 -> %s (%s)\n", nom, cible->Capture(nom) ? "ok" : "echec");
		}
		if (image == 100) {
			const char *nom = libre ? "pose-libre.png" : "pose.png";
			std::printf("[Sim] capture image 100 -> %s (%s)\n", nom, cible->Capture(nom) ? "ok" : "echec");
		}
		if ((int)image >= imageFin) tourne = false;
	}
	for (const outil::Element &e : moi.elements) {
		std::printf("[Sim] mur %u : (%d, %d) -> (%d, %d) cm\n", (unsigned)e.id, e.ax, e.az, e.bx, e.bz);
	}
	std::printf("[Sim] %d element(s), %d commande(s) dans l'historique\n", (int)moi.elements.size(), (int)moi.faites.size());
	if (journal != nullptr) std::fclose(journal);
	NkRenderer::Destroy(renderer);
	NkRenderer::Destroy(rEcran);
	NkDeviceFactory::Destroy(device);
	return 0;
}

#else

int main() {
	const bool libre = std::getenv("OUTIL_SANS_AIMANT") != nullptr;
	outil::Outil o;
	outil::ActionBool principal;
	outil::ActionBool coupe;
	for (int image = 1; image <= 110; ++image) {
		bool p = false, s = false;
		float x = 0.f, z = 0.f;
		outil::Viser(image, libre, p, s, x, z);
		principal.Synchroniser(p, true);
		coupe.Synchroniser(s, true);
		o.Avancer(principal.Etat(), coupe.Etat(), x, z);
		if (image == 19 || image == 50 || image == 79 || image == 80 || image == 100) {
			std::printf("image : %d, elements : %d, fantome : %d, faites : %d\n", image,
						(int)o.elements.size(), o.fantome.visible ? 1 : 0, (int)o.faites.size());
		}
	}
	for (const outil::Element& e : o.elements) {
		std::printf("mur %u : (%d, %d) -> (%d, %d) cm\n", (unsigned)e.id, e.ax, e.az, e.bx, e.bz);
	}
	return 0;
}

#endif
