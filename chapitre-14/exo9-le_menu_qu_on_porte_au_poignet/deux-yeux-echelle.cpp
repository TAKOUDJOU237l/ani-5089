// =============================================================================
//  deux-yeux.cpp  --  EXERCICE 9 : les deux images, et l'image noire.
//
//  La salle de etape5_salle.cpp, dessinee DEUX FOIS par image : une fois pour
//  l'oeil gauche, une fois pour l'oeil droit. Seule la POSITION de la camera
//  change (decalage le long de la droite de la tete) ; la salle soumise, la
//  lumiere, l'orientation, le champ de vision et la taille de rendu sont les
//  memes pour les deux yeux.
//
//  Deux cibles hors ecran de 640 x 720 (une par oeil), deux renderers de salle
//  (un par cible), un renderer d'ecran qui possede l'image et affiche les deux
//  cibles COTE A COTE dans la fenetre de 1280 x 720.
//
//  La tete est droite (orientation identite) : elle regarde -Z, sa droite est
//  +X.
//      tete       = (0,30 ; 1,70 ; 1,20)
//      ecart des yeux 63 mm -> demi-ecart 0,0315 m
//      oeil gauche = tete - (1,0,0) x 0,0315      oeil droit = tete + (1,0,0) x
//      0,0315
//
//  Lancements (depuis le dossier MaSalle) :
//      MaSalle.exe                       deux yeux : oeil-gauche.png,
//      oeil-droit.png (image 30), puis difference.png MASALLE_OUBLI=1
//      MaSalle.exe       "vue oubliee" : les DEUX cameras a la place de la tete
//      -> oubli-gauche.png,
//                                         oubli-droit.png, puis
//                                         difference-vue-oubliee.png
//      MASALLE_COMPARER=1 MaSalle.exe    ne dessine rien : relit les quatre
//      PNG, refait les deux comparaisons et
//                                         ecrit difference.txt (deux lignes,
//                                         produites par le programme)
//
//  La difference : pour chaque pixel, la plus grande difference sur les trois
//  canaux (rouge, vert, bleu) ; l'image de difference montre quatre fois cet
//  ecart, borne a 255 : NOIR = identique, plus c'est clair, plus les deux
//  images different. Un "pixel different" est un pixel dont l'ecart depasse 1.
// =============================================================================
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKWindow/NKMain.h"
#include "interrupteurs.cpp" // les interrupteurs : post-traitement et ombres
#define LOCOMOTION_SANS_BANC
#include "locomotion.cpp" // exercice 9 : deplacement au manche (decalage de monde)
#define PANNEAU_SANS_BANC
#include "panneau.cpp" // sprint 14, exercice 8 : un panneau lisible
#define MENU_SANS_BANC
#include "menu.cpp" // sprint 14, exercice 9 : un menu porte au poignet
#include "NKXR/NKXR.h" // les poses de mains du simulateur NKXR
namespace nkxr = nkentseu::xr;
#include <chrono>
#include <cstdio>
#include <cstdlib>

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"

#include "NKImage/Core/NkImage.h"
#include "NKMath/NkColor.h"

#include <cstdio>
#include <cstdlib>

using namespace nkentseu;
using namespace nkentseu::renderer;

static void ConfigureAppData(NkAppData &d) { d.appName = "MaSalle"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

// â”€â”€ Les dimensions de la salle (identiques a etape5_salle.cpp) â”€â”€â”€â”€â”€â”€â”€â”€â”€
const float32 kPiece = 4.00f;
const float32 kPlafond = 2.50f;
const float32 kMur = 0.10f;
const float32 kPorteL = 0.90f;
const float32 kPorteH = 2.00f;
const float32 kFenL = 1.20f;
const float32 kFenH = 1.00f;
const float32 kFenY = 1.40f;
const float32 kTableL = 1.20f;
const float32 kTableP = 0.80f;
const float32 kTableH = 0.75f;
const float32 kYeux = 1.70f;

const float32 kDemi = kPiece * 0.5f;

// â”€â”€ La tete et les yeux â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
const float32 kTeteX = 0.30f;
const float32 kTeteZ = 1.20f;
const float32 kEcartYeux = 0.063f;            // 63 mm
const float32 kDemiEcart = kEcartYeux * 0.5f; // 0,0315 m

// â”€â”€ La taille d'un oeil â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
Interrupteurs gInterrupteurs; // lu au demarrage dans nkmain
uint32 kLargeurOeil =
    640; // taille de base du simulateur ; multipliee par NK_ECHELLE (milliemes)
uint32 kHauteurOeil = 720;
NkVec3f gRegard = {0.f, 0.f, -1.f}; // direction du regard (par defaut : -Z)
// Sprint 14 : 0 rien, 1 mur + porte + source (ex. 10), 2 panneau (ex. 8), 3 menu ouvert, 4 menu range (ex. 9)
int gScene = 0;
int gPanneauCm = 75; // distance du panneau, en centimetres

void Pave(NkRender3D *r3d, NkMeshSystem *meshes, const NkVec3f &centre,
          const NkVec3f &taille, const NkVec3f &teinte,
          float32 rugosite = 1.f) {
  NkDrawCall3D dc;
  dc.mesh = meshes->GetCube();
  dc.transform = NkMat4f::Translate(centre) * NkMat4f::Scale(taille);
  dc.aabb = {{centre.x - taille.x * 0.5f, centre.y - taille.y * 0.5f,
              centre.z - taille.z * 0.5f},
             {centre.x + taille.x * 0.5f, centre.y + taille.y * 0.5f,
              centre.z + taille.z * 0.5f}};
  dc.tint = teinte;
  dc.metallic = 0.f;
  dc.roughness = rugosite;
  r3d->Submit(dc);
}

void SoumettreLaSalle(NkRender3D *r3d, NkMeshSystem *meshes) {
  const NkVec3f grisMur = {0.72f, 0.70f, 0.66f};
  const NkVec3f grisSol = {0.38f, 0.36f, 0.34f};
  const NkVec3f bois = {0.55f, 0.38f, 0.22f};
  const NkVec3f vitre = {0.75f, 0.85f, 0.92f};

  { // le sol : le plan est unitaire, une echelle S donne un cote S
    NkDrawCall3D dc;
    dc.mesh = meshes->GetPlane();
    dc.transform = NkMat4f::Scale({kPiece, 1.f, kPiece});
    dc.aabb = {{-kDemi, 0.f, -kDemi}, {kDemi, 0.f, kDemi}};
    dc.castShadow = gInterrupteurs.ombres;
    dc.tint = grisSol;
    dc.metallic = 0.f;
    dc.roughness = 1.f;
    r3d->Submit(dc);
  }

  const float32 yMur = kPlafond * 0.5f;
  const float32 bord = kDemi + kMur * 0.5f;

  Pave(r3d, meshes, {0.f, yMur, -bord}, {kPiece, kPlafond, kMur}, grisMur);
  Pave(r3d, meshes, {0.f, yMur, bord}, {kPiece, kPlafond, kMur}, grisMur);
  Pave(r3d, meshes, {-bord, yMur, 0.f}, {kMur, kPlafond, kPiece}, grisMur);
  Pave(r3d, meshes, {bord, yMur, 0.f}, {kMur, kPlafond, kPiece}, grisMur);

  Pave(r3d, meshes, {0.f, kPlafond + kMur * 0.5f, 0.f}, {kPiece, kMur, kPiece},
       grisMur);

  Pave(r3d, meshes, {-0.70f, kPorteH * 0.5f, -kDemi + 0.02f},
       {kPorteL, kPorteH, 0.04f}, bois, 0.6f);

  Pave(r3d, meshes, {-kDemi + 0.02f, kFenY, -0.90f}, {0.04f, kFenH, kFenL},
       vitre, 0.15f);
  Pave(r3d, meshes, {-kDemi + 0.02f, kFenY, 0.90f}, {0.04f, kFenH, kFenL},
       vitre, 0.15f);

  const float32 tx = 0.60f, tz = 0.70f;
  const float32 ep = 0.05f;
  Pave(r3d, meshes, {tx, kTableH - ep * 0.5f, tz}, {kTableL, ep, kTableP}, bois,
       0.5f);

  const float32 pied = 0.06f;
  const float32 hp = kTableH - ep;
  for (int i = 0; i < 4; ++i) {
    const float32 dx = ((i & 1) ? 1.f : -1.f) * (kTableL * 0.5f - pied);
    const float32 dz = ((i & 2) ? 1.f : -1.f) * (kTableP * 0.5f - pied);
    Pave(r3d, meshes, {tx + dx, hp * 0.5f, tz + dz}, {pied, hp, pied}, bois,
         0.6f);
  }

  Pave(r3d, meshes, {-1.10f, 0.50f, 1.20f}, {1.f, 1.f, 1.f},
       {0.85f, 0.80f, 0.30f}, 0.8f);
}

// ---- Sprint 14 : scenes des exercices 8, 9 et 10 ---------------------------------
static void CubeScene(NkRender3D *r3d, NkMeshSystem *meshes, float cx, float cy, float cz,
                      float sx, float sy, float sz, const NkVec3f &teinte) {
  Pave(r3d, meshes, {cx, cy, cz}, {sx, sy, sz}, teinte, 1.f);
}

// Exercice 10 : un mur a x = -0,85 m avec une porte de 38 cm, et une source (cube rouge) derriere.
static void SoumettreLeMur(NkRender3D *r3d, NkMeshSystem *meshes) {
  const NkVec3f gris = {0.55f, 0.55f, 0.58f};
  CubeScene(r3d, meshes, -0.85f, kPlafond * 0.5f, 1.095f, 0.10f, kPlafond, 1.81f, gris);
  CubeScene(r3d, meshes, -0.85f, kPlafond * 0.5f, -1.095f, 0.10f, kPlafond, 1.81f, gris);
  CubeScene(r3d, meshes, -0.10f, 1.20f, 0.f, 0.20f, 0.20f, 0.20f, {0.9f, 0.1f, 0.1f});
}

// Exercice 8 : le panneau, ancre au monde, lettres de hauteur calculee (pour 750 mm), face a +Z.
static void SoumettreLePanneau(NkRender3D *r3d, NkMeshSystem *meshes) {
  const double dens = panneau::DensiteAngulaire((int)kHauteurOeil, 70.0);
  const double hMm = panneau::HauteurDeLettreMm(750.0, dens);
  const auto cubes = panneau::ConstruirePanneau(panneau::TexteDuPanneau(), (float)(hMm / 1000.0), 0.f, kYeux, -1.7f);
  for (const auto &c : cubes)
    CubeScene(r3d, meshes, c.cx, c.cy, c.cz, c.sx, c.sy, c.sz,
              c.fond ? NkVec3f{0.06f, 0.07f, 0.12f} : NkVec3f{0.97f, 0.95f, 0.85f});
}

// ---- Exercice 9 : le menu porte au poignet, avec les poses LUES sur le simulateur NKXR ----------------
// Les poses de tete, de paume gauche et de visee droite viennent de LocateSpace / LocateActionPose. Mesure :
// dans le simulateur les mains sont fixees a la tete et ont son orientation. Le poignet qu'on tourne est donc
// SCRIPTE ici (rotation de la pose de paume autour de son axe X), et la visee est orientee par script vers le
// bouton SCORE (la position de la visee est, elle, lue sur le simulateur).
static menu::Pose gTeteM, gPaumeM, gViseeM;
static bool gPosesLues = false;

static menu::Pose VersPose(const nkxr::NkXrPose &p) {
  return {{p.position.x, p.position.y, p.position.z},
          {p.orientation.x, p.orientation.y, p.orientation.z, p.orientation.w}};
}

static bool LirePosesMenu() {
  nkxr::NkXrSessionDesc xd; // sans fenetre : le simulateur tourne sur sa pose de depart
  nkxr::NkXrApplyEnvOverrides(xd);
  nkxr::NkXrSession *session = nkxr::NkXrSession::Create(xd);
  if (session == nullptr) return false;
  nkxr::NkXrActionSet jeu;
  nkxr::NkXrActionDesc d;
  d.type = nkxr::NkXrActionType::NK_XR_ACTION_POSE;
  d.name = "visee-droite";
  d.usage = nkxr::NkXrActionUsage::NK_XR_USAGE_AIM_POSE;
  const nkxr::NkXrActionHandle hVisee = jeu.CreateAction(d);
  d.name = "paume-gauche";
  d.usage = nkxr::NkXrActionUsage::NK_XR_USAGE_GRIP_POSE_LEFT;
  const nkxr::NkXrActionHandle hPaume = jeu.CreateAction(d);
  session->AttachActionSet(jeu);
  const nkxr::NkXrSpace stage(nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE);
  const nkxr::NkXrSpace vue(nkxr::NkXrSpaceType::NK_XR_SPACE_VIEW);
  bool ok = false;
  for (int image = 0; image < 30; ++image) {
    nkxr::NkXrEvent xe;
    while (session->PollEvent(xe)) {
      if (xe.type == nkxr::NkXrEventType::NK_XR_EVENT_STATE_CHANGED &&
          xe.state == nkxr::NkXrSessionState::NK_XR_STATE_READY)
        session->Begin();
    }
    nkxr::NkXrFrameState fs;
    if (!session->WaitFrame(fs)) continue;
    session->BeginFrame();
    session->SyncActions();
    if (image == 29) {
      nkxr::NkXrPose pt, pp, pv;
      const bool a = session->LocateSpace(vue, stage, fs.predictedDisplayTime, pt);
      const bool b = session->LocateActionPose(hPaume, stage, fs.predictedDisplayTime, pp);
      const bool c = session->LocateActionPose(hVisee, stage, fs.predictedDisplayTime, pv);
      ok = a && b && c;
      gTeteM = VersPose(pt);
      gPaumeM = VersPose(pp);
      gViseeM = VersPose(pv);
    }
    nkxr::NkXrFrameEndInfo fe;
    fe.displayTime = fs.predictedDisplayTime;
    session->EndFrame(fe);
  }
  nkxr::NkXrSession::Destroy(session);
  gPosesLues = ok;
  std::printf("[menu] poses lues sur le simulateur : %s\n", ok ? "oui" : "NON");
  std::printf("[menu] tete   (%.3f, %.3f, %.3f)\n", (double)gTeteM.position.x, (double)gTeteM.position.y, (double)gTeteM.position.z);
  std::printf("[menu] paume  (%.3f, %.3f, %.3f)\n", (double)gPaumeM.position.x, (double)gPaumeM.position.y, (double)gPaumeM.position.z);
  std::printf("[menu] visee  (%.3f, %.3f, %.3f)\n", (double)gViseeM.position.x, (double)gViseeM.position.y, (double)gViseeM.position.z);
  return ok;
}

// Un pave ORIENTE par une pose (les Pave du reste du fichier ne tournent pas).
static void PaveOriente(NkRender3D *r3d, NkMeshSystem *meshes, const menu::Pose &pose, const NkVec3f &taille,
                        const NkVec3f &teinte) {
  nkxr::NkXrPose kp;
  kp.position = {pose.position.x, pose.position.y, pose.position.z};
  kp.orientation = NkQuatf(pose.orientation.x, pose.orientation.y, pose.orientation.z, pose.orientation.w);
  NkDrawCall3D dc;
  dc.mesh = meshes->GetCube();
  dc.transform = kp.ToMat4() * NkMat4f::Scale(taille);
  const float r = 0.5f * (taille.x + taille.y + taille.z); // boite englobante large, sans calcul fin
  dc.aabb = {{pose.position.x - r, pose.position.y - r, pose.position.z - r},
             {pose.position.x + r, pose.position.y + r, pose.position.z + r}};
  dc.tint = teinte;
  dc.metallic = 0.f;
  dc.roughness = 1.f;
  r3d->Submit(dc);
}

static void SoumettreLeMenu(NkRender3D *r3d, NkMeshSystem *meshes, bool ouvert) {
  using namespace menu;
  if (!gPosesLues) return;
  const float pi = 3.14159265f;
  const NkVec3f peau = {0.85f, 0.62f, 0.50f};
  const Pose poignet = gPaumeM * Pose{{0.f, 0.f, 0.f}, AutourDe({1.f, 0.f, 0.f}, ouvert ? 0.f : pi * 0.5f)};
  // la tete : un cube, et un nez dans la direction du regard
  PaveOriente(r3d, meshes, gTeteM, {0.20f, 0.24f, 0.20f}, {0.45f, 0.45f, 0.50f});
  PaveOriente(r3d, meshes, gTeteM * Pose{{0.f, 0.f, -0.14f}, Quat{}}, {0.05f, 0.05f, 0.08f}, {0.9f, 0.9f, 0.9f});
  // la main gauche : une dalle mince dont l'epaisseur suit la normale de la paume (axe Z local)
  PaveOriente(r3d, meshes, poignet, {0.09f, 0.10f, 0.02f}, peau);
  for (int i = 1; i <= 4; ++i) { // la normale de la paume, en jaune
    const Pose n = poignet * Pose{{0.f, 0.f, 0.03f + 0.025f * i}, Quat{}};
    PaveOriente(r3d, meshes, n, {0.015f, 0.015f, 0.015f}, {0.95f, 0.85f, 0.1f});
  }
  PaveOriente(r3d, meshes, gViseeM, {0.05f, 0.05f, 0.12f}, peau); // la main droite, a sa pose de visee
  std::printf("[menu] %s : produit scalaire %.3f, seuil %.2f -> menu %s\n", ouvert ? "poignet tourne" : "poignet baisse",
              (double)ProduitScalaire(poignet, gTeteM), (double)kSeuil, MenuVisible(poignet, gTeteM) ? "visible" : "cache");
  if (!MenuVisible(poignet, gTeteM)) return;

  const Pose pm = PoseDuMenu(poignet); // COMPOSITION : pose du menu = pose de paume * decalage local
  PaveOriente(r3d, meshes, pm * Pose{{0.f, 0.f, -0.012f}, Quat{}}, {0.20f, 0.26f, 0.01f}, {0.08f, 0.08f, 0.14f});
  // la visee : position lue sur le simulateur, orientation scriptee vers le bouton SCORE
  const V3 cible = CentreDuBouton(pm, 1) + Tourner(pm.orientation, V3{0.02f, 0.f, 0.f});
  const Pose visee = {gViseeM.position, DeVers(V3{0.f, 0.f, -1.f}, cible - gViseeM.position)};
  const Pointage pt = Viser(visee, pm);
  for (int i = 0; i < kNbBoutons; ++i) {
    const Pose pb = pm * Pose{CentreLocalDuBouton(i), Quat{}};
    PaveOriente(r3d, meshes, pb, {kLargeurBouton, kHauteurBouton, 0.01f},
                i == pt.bouton ? NkVec3f{0.95f, 0.55f, 0.10f} : NkVec3f{0.15f, 0.30f, 0.65f});
    const auto lettres = panneau::ConstruirePanneau(NomBouton(i), 0.02f, 0.f, 0.f, 0.f, 20);
    for (const auto &l : lettres)
      if (!l.fond) {
        const Pose pl = pb * Pose{{l.cx, l.cy, 0.008f}, Quat{}};
        PaveOriente(r3d, meshes, pl, {l.sx, l.sy, l.sz}, {1.f, 1.f, 1.f});
      }
  }
  std::printf("[menu] rayon de la visee droite -> bouton %d (%s)\n", pt.bouton, NomBouton(pt.bouton));
  for (int k = 0; k <= 30; ++k) { // le rayon, de la pose de visee jusqu'a l'impact
    const V3 q = visee.position + (pt.impact - visee.position) * (k / 30.f);
    PaveOriente(r3d, meshes, Pose{q, Quat{}}, {0.006f, 0.006f, 0.006f}, {0.3f, 0.95f, 0.95f});
  }
}

static void SoumettreLaScene(NkRender3D *r3d, NkMeshSystem *meshes) {
  if (gScene == 1) SoumettreLeMur(r3d, meshes);
  else if (gScene == 2) SoumettreLePanneau(r3d, meshes);
  else if (gScene == 3 || gScene == 4) SoumettreLeMenu(r3d, meshes, gScene == 3);
}


// â”€â”€ Dessiner la salle, vue d'un oeil place en `pos` â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
// Le renderer dessine dans SA cible ; son graphe s'execute sur le tampon de
// commandes de l'ecran. Tout ce qui n'est pas la position est identique d'un
// oeil a l'autre : orientation (regard -Z, haut +Y), champ de vision, plans,
// lumiere, salle.
void DessinerOeil(NkRenderer *rOeil, NkICommandBuffer *cmd, const NkVec3f &pos,
                  uint64 image) {
  NkRender3D *r3d = rOeil->GetRender3D();

  // Ce que BeginFrame ferait si ce renderer possedait l'image. Chaque oeil le
  // rejoue pour LUI-MEME : sans ResetFrame, le second oeil herite de l'etat du
  // premier.
  rOeil->FlushGraphRebuilds();
  r3d->ResetFrame();
  if (auto *mc = rOeil->GetMaterialCollection()) {
    mc->Upload();
  }

  NkCamera3DData cd;
  cd.position = pos;
  cd.target = {pos.x + gRegard.x, pos.y + gRegard.y,
               pos.z + gRegard.z}; // meme regard pour les deux yeux (defaut -Z)
  cd.up = {0.f, 1.f, 0.f};
  cd.fovY = 70.f;
  cd.aspect = (float32)kLargeurOeil / (float32)kHauteurOeil;
  cd.nearPlane = 0.05f;
  cd.farPlane = 100.f;

  NkSceneContext sctx;
  sctx.camera = NkCamera3D(cd);
  sctx.time = (float32)image / 60.f;
  r3d->SetIBLStrength(0.35f);

  NkLightDesc soleil;
  soleil.type = NkLightType::NK_DIRECTIONAL;
  soleil.direction = {-0.5f, -1.f, -0.35f};
  soleil.color = {1.f, 0.96f, 0.88f};
  soleil.intensity = 3.f;
  soleil.castShadow = gInterrupteurs.ombres;
  sctx.lights.PushBack(soleil);

  r3d->BeginScene(sctx);
  SoumettreLaSalle(r3d, rOeil->GetMeshSystem());
  SoumettreLaScene(r3d, rOeil->GetMeshSystem());

  if (auto *graph = rOeil->GetRenderGraph()) {
    graph->Execute(cmd);
  }
}

// â”€â”€ La comparaison, faite par le programme â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€â”€
struct Difference {
  long long pixelsDifferents = 0; // pixels dont l'ecart depasse 1
  long long total = 0;            // nombre de pixels compares
  int ecartMax = 0;
  bool ok = false;
};

int AbsInt(int v) { return v < 0 ? -v : v; }

int Max3i(int a, int b, int c) {
  int m = a > b ? a : b;
  return m > c ? m : c;
}

// Compare deux fichiers image pixel par pixel et ecrit l'image de la
// difference.
Difference Comparer(const char *fichierA, const char *fichierB,
                    const char *sortiePng) {
  Difference r;
  NkImage a, b;
  if (!a.Load(fichierA, 4) || !b.Load(fichierB, 4) || !a.IsValid() ||
      !b.IsValid()) {
    std::printf("Comparer : impossible de relire %s ou %s\n", fichierA,
                fichierB);
    return r;
  }
  const int largeur = a.Width() < b.Width() ? a.Width() : b.Width();
  const int hauteur = a.Height() < b.Height() ? a.Height() : b.Height();
  NkImage diff = NkImage::Create((uint32)largeur, (uint32)hauteur, 4);
  for (int y = 0; y < hauteur; ++y) {
    for (int x = 0; x < largeur; ++x) {
      const auto pa = a.GetPixel(x, y);
      const auto pb = b.GetPixel(x, y);
      const int ecart =
          Max3i(AbsInt((int)pa.r - (int)pb.r), AbsInt((int)pa.g - (int)pb.g),
                AbsInt((int)pa.b - (int)pb.b));
      if (ecart > 1)
        ++r.pixelsDifferents;
      if (ecart > r.ecartMax)
        r.ecartMax = ecart;
      ++r.total;
      int v = 4 * ecart; // quatre fois l'ecart, borne a 255
      if (v > 255)
        v = 255;
      diff.SetPixel(x, y, math::NkColor((uint8)v, (uint8)v, (uint8)v, 255));
    }
  }
  diff.SavePNG(sortiePng);
  r.ok = true;
  return r;
}

void AfficherLigne(const char *nom, const Difference &d) {
  std::printf("%s : %lld pixels sur %lld, ecart max %d\n", nom,
              d.pixelsDifferents, d.total, d.ecartMax);
}

} // namespace

int nkmain(const NkEntryState &state) {
  (void)state;

  // Echelle de rendu en milliemes (1000 = 1,00), lue dans l'environnement :
  // NK_ECHELLE=700
  int echelle = 1000;
  {
    const char *e = std::getenv("NK_ECHELLE");
    echelle = (e != nullptr) ? std::atoi(e) : 1000;
    if (echelle >= 200 && echelle <= 2000) {
      kLargeurOeil =
          (uint32)(640 * echelle / 1000); // chaque dimension tronquee seule
      kHauteurOeil = (uint32)(720 * echelle / 1000);
    }
    std::printf("[DeuxYeux] echelle %d : %u x %u pixels par oeil\n", echelle,
                (unsigned)kLargeurOeil, (unsigned)kHauteurOeil);
  }

  // â”€â”€ Mode comparaison seule : relit les quatre PNG, ecrit difference.txt â”€
  const char *comparer = std::getenv("MASALLE_COMPARER");
  if (comparer && comparer[0] == '1') {
    const Difference deux =
        Comparer("oeil-gauche.png", "oeil-droit.png", "difference.png");
    const Difference oubli = Comparer("oubli-gauche.png", "oubli-droit.png",
                                      "difference-vue-oubliee.png");
    FILE *f = std::fopen("difference.txt", "w");
    if (deux.ok) {
      AfficherLigne("deux yeux", deux);
      if (f)
        std::fprintf(f, "deux yeux : %lld pixels sur %lld, ecart max %d\n",
                     deux.pixelsDifferents, deux.total, deux.ecartMax);
    }
    if (oubli.ok) {
      AfficherLigne("vue oubliee", oubli);
      if (f)
        std::fprintf(f, "vue oubliee : %lld pixels sur %lld, ecart max %d\n",
                     oubli.pixelsDifferents, oubli.total, oubli.ecartMax);
    }
    if (f)
      std::fclose(f);
    return (deux.ok && oubli.ok) ? 0 : 1;
  }

  const char *oubliEnv = std::getenv("MASALLE_OUBLI");
  const bool oubli = (oubliEnv != nullptr && oubliEnv[0] == '1');

  // Les positions des deux yeux. Vue normale : decalage de 31,5 mm de part et
  // d'autre de la tete, le long de sa droite (+X). Vue oubliee : le decalage
  // est oublie, les deux cameras sont a la place de la tete.
  const NkVec3f tete = {kTeteX, kYeux, kTeteZ};
  NkVec3f posGauche = {tete.x - kDemiEcart, tete.y, tete.z};
  NkVec3f posDroit = {tete.x + kDemiEcart, tete.y, tete.z};
  if (oubli) {
    posGauche = tete;
    posDroit = tete;
  }

  // Exercice 9 : MASALLE_LOCO=1 version naturelle (fautive), =2 version corrigee.
  // Regard a 45 degres vers le bas, manche a fond vers l'avant pendant 72 images
  // (une seconde a 72 Hz, pas fixe), puis capture. N'ecrit AUCUN autre fichier.
  int locoMode = 0;
  {
    const char *l = std::getenv("MASALLE_LOCO");
    if (l != nullptr && (l[0] == '1' || l[0] == '2'))
      locoMode = l[0] - '0';
  }
  NkVec3f teteLoco = tete;
  if (locoMode != 0)
    gRegard = {0.f, -0.7071f, -0.7071f};

  // Sprint 14 : MASALLE_MUR=1 (ex. 10), MASALLE_PANNEAU=75|150|300 (ex. 8, distance en cm),
  // MASALLE_MENU=1 (menu ouvert) ou 2 (menu range) (ex. 9). Capture a l'image 30, puis arret,
  // et AUCUN fichier de mesure n'est ecrit.
  if (std::getenv("MASALLE_MUR") != nullptr) {
    gScene = 1;
    gRegard = {1.f, 0.f, 0.f};
    posGauche = {-1.6f, kYeux, -kDemiEcart};
    posDroit = {-1.6f, kYeux, kDemiEcart};
  } else if (const char *p = std::getenv("MASALLE_PANNEAU")) {
    gScene = 2;
    gPanneauCm = std::atoi(p);
    if (gPanneauCm < 30) gPanneauCm = 75;
    const float z = -1.7f + gPanneauCm / 100.f;
    posGauche = {-kDemiEcart, kYeux, z};
    posDroit = {kDemiEcart, kYeux, z};
  } else if (const char *m = std::getenv("MASALLE_MENU")) {
    gScene = (m[0] == '2') ? 4 : 3;
    LirePosesMenu(); // poses de tete, paume gauche et visee droite, lues sur le simulateur NKXR
    // Camera d'OBSERVATEUR (les mains sont fixees a la tete : vue de la tete, la paume reste hors champ).
    gRegard = {1.12f, -0.11f, -1.05f};
    posGauche = {-1.3f - kDemiEcart, 1.55f, 0.9f};
    posDroit = {-1.3f + kDemiEcart, 1.55f, 0.9f};
  }
  const bool sceneMode = gScene != 0;

  NkWindowConfig cfg;
  cfg.title = oubli ? "Deux yeux - vue oubliee" : "Deux yeux";
  cfg.width = 1280;
  cfg.height = 720;
  cfg.centered = true;
  // Pour mesurer le cout du rendu, la synchronisation verticale masque le temps
  // : NK_VSYNC=0 la coupe.
  {
    const char *v = std::getenv("NK_VSYNC");
    cfg.vsync = !(v != nullptr && v[0] == '0');
  }

  NkWindow fenetre(cfg);
  if (!fenetre.IsValid()) {
    std::printf("[DeuxYeux] la fenetre n'a pas pu s'ouvrir\n");
    return 1;
  }

  NkDeviceInitInfo devInit{};
  devInit.surface = fenetre.GetSurfaceDesc();
  devInit.width = fenetre.GetSize().x;
  devInit.height = fenetre.GetSize().y;

  NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInit);
  if (device == nullptr) {
    std::printf("[DeuxYeux] aucune API graphique disponible\n");
    return 1;
  }

  // â”€â”€ Le renderer d'ecran : il POSSEDE l'image (BeginFrame / Present /
  // EndFrame), il ne dessine que du 2D â”€â”€
  NkRendererConfig cfgEcran =
      NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height);
  NkRenderer *rEcran = NkRenderer::Create(device, cfgEcran);
  if (rEcran == nullptr || !rEcran->Initialize()) {
    std::printf("[DeuxYeux] le renderer d'ecran n'a pas pu s'initialiser\n");
    NkDeviceFactory::Destroy(device);
    return 1;
  }

  // â”€â”€ Deux cibles hors ecran de 640 x 720, une par oeil, relisibles â”€â”€â”€â”€â”€â”€
  NkOffscreenDesc od;
  od.width = kLargeurOeil;
  od.height = kHauteurOeil;
  od.hasDepth = true;
  od.hdr = false;
  od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
  od.readable = true;
  od.readback = true; // sans quoi Capture() ne peut rien relire

  od.name = "DeuxYeux_Gauche";
  NkOffscreenTarget *cibleG = rEcran->CreateOffscreen(od);
  od.name = "DeuxYeux_Droit";
  NkOffscreenTarget *cibleD = rEcran->CreateOffscreen(od);
  if (cibleG == nullptr || cibleD == nullptr) {
    std::printf("[DeuxYeux] cible hors ecran refusee\n");
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    return 1;
  }

  // â”€â”€ Deux renderers de salle, un par oeil : le meme reglage, chacun SA cible
  // â”€â”€ SetFinalColorTarget reconstruit le graphe : on le fait UNE fois, ici,
  // jamais dans la boucle.
  NkRendererConfig cfgSalle =
      NkRendererConfig::ForGame(devInit.api, devInit.width, devInit.height);
  cfgSalle.Disable(NK_SS_RENDER2D);
  cfgSalle.Disable(NK_SS_TEXT);
  cfgSalle.Disable(NK_SS_OVERLAY);
  cfgSalle.Enable(NK_SS_OFFSCREEN);

  // Interrupteurs de diagnostic (interrupteurs.cpp) : le post-traitement se
  // coupe ici, a la creation des renderers, par NK_POST=0 ou interrupteurs.txt,
  // sans recompiler. Il porte le tonemap, le bloom, le FXAA et le SSAO.
  gInterrupteurs = LireInterrupteurs();
  if (!gInterrupteurs.postTraitement)
    cfgSalle.Disable(NK_SS_POST_PROCESS);

	// Un interrupteur par effet : on n'ecrit que pour COUPER, les valeurs par defaut ne changent pas.
	if (!gInterrupteurs.occultation) cfgSalle.postProcess.ssao = false;
	if (!gInterrupteurs.bloom) cfgSalle.postProcess.bloom = false;
	if (!gInterrupteurs.fxaa) cfgSalle.postProcess.fxaa = false;
	if (!gInterrupteurs.tonemap) cfgSalle.postProcess.aces = false;
  std::printf("[DeuxYeux] post-traitement : %s, ombres : %s\n",
              gInterrupteurs.postTraitement ? "allume" : "COUPE",
              gInterrupteurs.ombres ? "allumees" : "eteintes");

  NkRenderer *rGauche = NkRenderer::Create(device, cfgSalle);
  NkRenderer *rDroit = NkRenderer::Create(device, cfgSalle);
  if (rGauche == nullptr || !rGauche->Initialize() || rDroit == nullptr ||
      !rDroit->Initialize()) {
    std::printf("[DeuxYeux] un renderer de salle n'a pas pu s'initialiser\n");
    NkRenderer::Destroy(rDroit);
    NkRenderer::Destroy(rGauche);
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    return 1;
  }
  rGauche->SetFinalColorTarget(
      rEcran->GetTextures()->GetRHIHandle(cibleG->GetColorResult()));
  rGauche->SetRenderSizeOverride(kLargeurOeil, kHauteurOeil);
  rDroit->SetFinalColorTarget(
      rEcran->GetTextures()->GetRHIHandle(cibleD->GetColorResult()));
  rDroit->SetRenderSizeOverride(kLargeurOeil, kHauteurOeil);

  std::printf("[DeuxYeux] mode %s : oeil gauche (%.4f, %.4f, %.4f), oeil droit "
              "(%.4f, %.4f, %.4f)\n",
              oubli ? "vue oubliee" : "deux yeux", (double)posGauche.x,
              (double)posGauche.y, (double)posGauche.z, (double)posDroit.x,
              (double)posDroit.y, (double)posDroit.z);

  // Les deux captures sont prises a la MEME image : l'image 30, apres que les
  // deux yeux ont ete dessines.
  const uint64 imageDeCapture = (locoMode != 0) ? 72 : 30;
  const char *nomGauche = oubli ? "oubli-gauche.png" : "oeil-gauche.png";
  if (locoMode == 1) nomGauche = "regard-bas.png";
  if (locoMode == 2) nomGauche = "corrige.png";
  const char *nomDroit = oubli ? "oubli-droit.png" : "oeil-droit.png";
  if (locoMode != 0) nomDroit = "loco-droit.png"; // ne pas deposer
  const char *nomDiff = oubli ? "difference-vue-oubliee.png" : "difference.png";
  if (locoMode != 0) nomDiff = "loco-difference.png"; // ne pas deposer
  if (sceneMode) {
    nomDroit = "scene-droit.png"; // ne pas deposer
    nomDiff = "scene-difference.png"; // ne pas deposer
    if (gScene == 1) nomGauche = "avant.png";
    if (gScene == 2) nomGauche = (gPanneauCm == 75) ? "a-75cm.png" : (gPanneauCm == 150 ? "a-150cm.png" : "a-300cm.png");
    if (gScene == 3) nomGauche = "ouvert.png";
    if (gScene == 4) nomGauche = "range.png";
  }

  uint64 image = 0;
  // Mesure : 100 images, de l'image 31 a l'image 130 (la capture de l'image 30
  // est exclue).
  using Horloge = std::chrono::steady_clock;
  const uint64 premiereMesuree = 31, derniereMesuree = 130;
  long long sommeTotalUs = 0, sommeCpuUs = 0, nbMesurees = 0;
  bool tourne = true;
  bool captureFaite = false;

  while (tourne && fenetre.IsOpen()) {
    const auto debutImage = Horloge::now();
    const uint64 indiceImage = image;
    long long cpuImageUs = 0;
    NkEvent *ev = nullptr;
    while (NkEvents().PollEvent(ev)) {
      if (ev->As<NkWindowCloseEvent>() != nullptr) {
        tourne = false;
      }
    }
    if (!tourne)
      break;

    // Exercice 9 : le manche est pousse a fond vers l'avant pendant 72 images.
    if (locoMode != 0 && image < 72) {
      const float dtFixe = BornerLePas(1.f / 72.f);
      const NkVec3f r = gRegard;
      Vec3 pas = {0.f, 0.f, 0.f};
      if (locoMode == 1) {
        pas = DeplacementNaturel({r.x, r.y, r.z}, {1.f, 0.f, 0.f}, 0.f, 1.f, dtFixe, 2.5f);
      } else {
        DeplacementCorrige({r.x, r.y, r.z}, 0.f, 1.f, dtFixe, 2.5f, pas);
      }
      teteLoco = {teteLoco.x + pas.x, teteLoco.y + pas.y, teteLoco.z + pas.z};
      posGauche = {teteLoco.x - kDemiEcart, teteLoco.y, teteLoco.z};
      posDroit = {teteLoco.x + kDemiEcart, teteLoco.y, teteLoco.z};
    }

    if (rEcran->BeginFrame()) {
      NkICommandBuffer *cmd = rEcran->GetCmd();

      // Oeil gauche puis oeil droit : la meme salle, deux positions.
      const auto debutCpu = Horloge::now();
      DessinerOeil(rGauche, cmd, posGauche, image);
      DessinerOeil(rDroit, cmd, posDroit, image);
      cpuImageUs = std::chrono::duration_cast<std::chrono::microseconds>(
                       Horloge::now() - debutCpu)
                       .count();

      // Les deux images, cote a cote dans la fenetre : gauche a x = 0, droite a
      // x = 640.
      if (auto *r2d = rEcran->GetRender2D()) {
        r2d->DrawImage(
            cibleG->GetColorResult(),
            {0.f, 0.f, (float32)kLargeurOeil, (float32)kHauteurOeil});
        r2d->DrawImage(cibleD->GetColorResult(),
                       {(float32)kLargeurOeil, 0.f, (float32)kLargeurOeil,
                        (float32)kHauteurOeil});
      }

      rEcran->Present();
      rEcran->EndFrame();
    }

    ++image;

    if (indiceImage >= premiereMesuree && indiceImage <= derniereMesuree) {
      sommeTotalUs += std::chrono::duration_cast<std::chrono::microseconds>(
                          Horloge::now() - debutImage)
                          .count();
      sommeCpuUs += cpuImageUs;
      ++nbMesurees;
    }
    if (image > derniereMesuree + 1)
      tourne = false; // 100 images mesurees : on s'arrete
    if ((locoMode != 0 || sceneMode) && image > imageDeCapture)
      tourne = false; // mode locomotion : on s'arrete apres la capture

    if (image == imageDeCapture && !captureFaite) {
      const bool okG = cibleG->Capture(nomGauche);
      const bool okD = cibleD->Capture(nomDroit);
      std::printf("[DeuxYeux] capture image %llu : %s (%s), %s (%s)\n",
                  (unsigned long long)image, nomGauche, okG ? "ok" : "echec",
                  nomDroit, okD ? "ok" : "echec");
      captureFaite = true;
      if (okG && okD) {
        const Difference d = Comparer(nomGauche, nomDroit, nomDiff);
        if (d.ok) {
          AfficherLigne(oubli ? "vue oubliee" : "deux yeux", d);
          std::printf("[DeuxYeux] image de difference : %s\n", nomDiff);
        }
      }
      // on continue : il faut encore mesurer 100 images
    }
  }

  if (locoMode != 0)
    std::printf("[DeuxYeux] locomotion %d : tete finale (%.3f, %.3f, %.3f)\n", locoMode,
                (double)teteLoco.x, (double)teteLoco.y, (double)teteLoco.z);
  std::printf("[DeuxYeux] %llu images\n", (unsigned long long)image);

  if (nbMesurees >= 100) {
    const long long totalMoyen =
        sommeTotalUs /
        nbMesurees; // temps d'image, horloge murale, en microsecondes
    const long long cpuMoyen =
        sommeCpuUs / nbMesurees; // temps passe dans nos appels de dessin
    const long long attenteCarte = totalMoyen > cpuMoyen
                                       ? totalMoyen - cpuMoyen
                                       : 0; // ESTIMATION du temps GPU
    const long long pixels = (long long)kLargeurOeil * (long long)kHauteurOeil;
    const long long cadence = totalMoyen > 0
                                  ? 100000000LL / totalMoyen
                                  : 0; // centiemes d'images par seconde
    char nom[64];
    std::snprintf(nom, sizeof(nom), "mesure-echelle-%d.txt", echelle);
    FILE *fm = std::fopen(nom, "w");
    if (fm) {
      std::fprintf(fm,
                   "echelle : %d, pixels : %lld, gpu : %lld, cpu : %lld, "
                   "cadence : %lld\n",
                   echelle, pixels, attenteCarte, cpuMoyen, cadence);
      std::fclose(fm);
    }
    std::printf("[DeuxYeux] mesure sur %lld images : total %lld us, cpu %lld "
                "us, attente carte estimee %lld us -> %s\n",
                nbMesurees, totalMoyen, cpuMoyen, attenteCarte, nom);
  } else {
    std::printf("[DeuxYeux] mesure incomplete (%lld images)\n", nbMesurees);
  }

  NkRenderer::Destroy(rDroit);
  NkRenderer::Destroy(rGauche);
  NkRenderer::Destroy(rEcran);
  NkDeviceFactory::Destroy(device);
  return captureFaite ? 0 : 2;
}