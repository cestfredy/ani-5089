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

static void ConfigureAppData(NkAppData& d) {
    d.appName = "MaSalle";
}
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

const float32 PIECE = 4.00f;
const float32 PLAFOND = 2.50f;
const float32 MUR = 0.10f;
const float32 PORTE_L = 0.90f;
const float32 PORTE_H = 2.00f;
const float32 FEN_L = 1.20f;
const float32 FEN_H = 1.00f;
const float32 FEN_Y = 1.40f;
const float32 TABLE_L = 1.20f;
const float32 TABLE_P = 0.80f;
const float32 TABLE_H = 0.75f;
const float32 DEMI = PIECE * 0.5f;


const float32 ECART_DES_YEUX = 0.063f;
const uint32 OEIL_L = 800;
const uint32 OEIL_H = 900;
const float32 SEUIL_DU_MENU = 0.70f;
const float32 BOUTON_L = 0.12f;
const float32 BOUTON_H = 0.028f;
const float32 ECART_DES_BOUTONS = 0.036f;
const int32 BOUTONS = 3;
const float32 PORTEE_DU_RAYON = 1.0f;
const float32 PAS_DU_RAYON = 0.01f;
const float32 INCLINAISON_DE_LA_PAUME = 40.f;
const uint64 FIN_DU_POIGNET_TOURNE = 40;

struct Oeil {
    NkOffscreenTarget* cible = nullptr;
    NkRenderer* rendu = nullptr;
};

struct Tete {
    NkVec3f position = {0.f, 1.60f, 0.80f};
    float32 lacet = 0.f;
    float32 tangage = -35.f;
    float32 roulis = 0.f;
};

struct Repere {
    NkVec3f avant;
    NkVec3f droite;
    NkVec3f haut;
};

struct Pose {
    NkVec3f position;
    NkVec3f droite;
    NkVec3f haut;
    NkVec3f avant;
};

struct Pointage {
    bool touche = false;
    NkVec3f point = {0.f, 0.f, 0.f};
    int32 bouton = -1;
};

struct Scene {
    Pose paumeGauche;
    Pose menu;
    bool menuVisible = false;
    Pose paumeDroite;
    Pose viseeDroite;
    Pointage pointage;
};

static void Pave(NkRender3D* r3d, NkMeshSystem* meshes, const NkVec3f& centre,
                 const NkVec3f& taille, const NkVec3f& teinte, float32 rugosite) {
    NkDrawCall3D dc;
    dc.mesh = meshes->GetCube();
    dc.transform = NkMat4f::Translate(centre) * NkMat4f::Scale(taille);
    NkVec3f moitie = taille * 0.5f;
    dc.aabb = {centre - moitie, centre + moitie};
    dc.tint = teinte;
    dc.metallic = 0.f;
    dc.roughness = rugosite;
    r3d->Submit(dc);
}

static void SoumettreLeSol(NkRender3D* r3d, NkMeshSystem* meshes) {
    NkDrawCall3D dc;
    dc.mesh = meshes->GetPlane();
    dc.transform = NkMat4f::Scale({PIECE, 1.f, PIECE});
    dc.aabb = {{-DEMI, 0.f, -DEMI}, {DEMI, 0.f, DEMI}};
    dc.castShadow = false;
    dc.tint = {0.38f, 0.36f, 0.34f};
    dc.metallic = 0.f;
    dc.roughness = 1.f;
    r3d->Submit(dc);
}

static void SoumettreLaTable(NkRender3D* r3d, NkMeshSystem* meshes, const NkVec3f& bois) {
    const float32 tx = 0.60f;
    const float32 tz = 0.70f;
    const float32 ep = 0.05f;
    const float32 pied = 0.06f;
    const float32 hp = TABLE_H - ep;
    Pave(r3d, meshes, {tx, TABLE_H - ep * 0.5f, tz}, {TABLE_L, ep, TABLE_P}, bois, 0.5f);
    for (int32 i = 0; i < 4; ++i) {
        float32 sx = 1.f;
        float32 sz = 1.f;
        if ((i & 1) == 0) {
            sx = -1.f;
        }
        if ((i & 2) == 0) {
            sz = -1.f;
        }
        float32 dx = sx * (TABLE_L * 0.5f - pied);
        float32 dz = sz * (TABLE_P * 0.5f - pied);
        Pave(r3d, meshes, {tx + dx, hp * 0.5f, tz + dz}, {pied, hp, pied}, bois, 0.6f);
    }
}

static void SoumettreLaSalle(NkRender3D* r3d, NkMeshSystem* meshes) {
    const NkVec3f grisMur = {0.72f, 0.70f, 0.66f};
    const NkVec3f bois = {0.55f, 0.38f, 0.22f};
    const NkVec3f vitre = {0.75f, 0.85f, 0.92f};
    const float32 yMur = PLAFOND * 0.5f;
    const float32 bord = DEMI + MUR * 0.5f;

    SoumettreLeSol(r3d, meshes);
    Pave(r3d, meshes, {0.f, yMur, -bord}, {PIECE, PLAFOND, MUR}, grisMur, 1.f);
    Pave(r3d, meshes, {0.f, yMur, bord}, {PIECE, PLAFOND, MUR}, grisMur, 1.f);
    Pave(r3d, meshes, {-bord, yMur, 0.f}, {MUR, PLAFOND, PIECE}, grisMur, 1.f);
    Pave(r3d, meshes, {bord, yMur, 0.f}, {MUR, PLAFOND, PIECE}, grisMur, 1.f);
    Pave(r3d, meshes, {0.f, PLAFOND + MUR * 0.5f, 0.f}, {PIECE, MUR, PIECE}, grisMur, 1.f);
    Pave(r3d, meshes, {-0.70f, PORTE_H * 0.5f, -DEMI + 0.02f}, {PORTE_L, PORTE_H, 0.04f}, bois,
         0.6f);
    Pave(r3d, meshes, {-DEMI + 0.02f, FEN_Y, -0.90f}, {0.04f, FEN_H, FEN_L}, vitre, 0.15f);
    Pave(r3d, meshes, {-DEMI + 0.02f, FEN_Y, 0.90f}, {0.04f, FEN_H, FEN_L}, vitre, 0.15f);
    SoumettreLaTable(r3d, meshes, bois);
    Pave(r3d, meshes, {-1.10f, 0.50f, 1.20f}, {1.f, 1.f, 1.f}, {0.85f, 0.80f, 0.30f}, 0.8f);
}

static float32 Radians(float32 degres) {
    return degres * 3.14159265f / 180.f;
}

static Repere RepereDeLaTete(const Tete& tete) {
    float32 cl = std::cos(Radians(tete.lacet));
    float32 sl = std::sin(Radians(tete.lacet));
    float32 ct = std::cos(Radians(tete.tangage));
    float32 st = std::sin(Radians(tete.tangage));
    float32 cr = std::cos(Radians(tete.roulis));
    float32 sr = std::sin(Radians(tete.roulis));
    NkVec3f avant = {-sl * ct, st, -cl * ct};
    NkVec3f droiteAPlat = {cl, 0.f, -sl};
    NkVec3f hautAPlat = {sl * st, ct, cl * st};
    Repere r;
    r.avant = avant;
    r.droite = droiteAPlat * cr + hautAPlat * sr;
    r.haut = hautAPlat * cr - droiteAPlat * sr;
    return r;
}

static float32 Scalaire(const NkVec3f& a, const NkVec3f& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static NkVec3f Vectoriel(const NkVec3f& a, const NkVec3f& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

static NkVec3f Normer(const NkVec3f& v) {
    float32 l = std::sqrt(Scalaire(v, v));
    if (l <= 0.f) {
        return v;
    }
    return v * (1.f / l);
}

static Pose PoseVers(const NkVec3f& position, const NkVec3f& avant, const NkVec3f& hautVoulu) {
    Pose p;
    p.position = position;
    p.avant = Normer(avant);
    p.droite = Normer(Vectoriel(hautVoulu, p.avant));
    p.haut = Vectoriel(p.avant, p.droite);
    return p;
}

static NkVec3f DansLaPose(const Pose& p, const NkVec3f& local) {
    return p.droite * local.x + p.haut * local.y + p.avant * local.z;
}

static Pose Composer(const Pose& parent, const Pose& locale) {
    Pose p;
    p.position = parent.position + DansLaPose(parent, locale.position);
    p.droite = DansLaPose(parent, locale.droite);
    p.haut = DansLaPose(parent, locale.haut);
    p.avant = DansLaPose(parent, locale.avant);
    return p;
}

static Pose Tangage(float32 degres) {
    float32 c = std::cos(Radians(degres));
    float32 s = std::sin(Radians(degres));
    Pose p;
    p.position = {0.f, 0.f, 0.f};
    p.droite = {1.f, 0.f, 0.f};
    p.haut = {0.f, c, s};
    p.avant = {0.f, -s, c};
    return p;
}

static Pose MenuSurLaPaume(const Pose& paume) {
    Pose locale;
    locale.position = {0.f, 0.10f, 0.03f};
    locale.droite = {1.f, 0.f, 0.f};
    locale.haut = {0.f, 1.f, 0.f};
    locale.avant = {0.f, 0.f, 1.f};
    return Composer(paume, locale);
}

static bool PaumeVersLeVisage(const Pose& paume, const NkVec3f& oeil, float32* produit) {
    NkVec3f versLOeil = Normer(oeil - paume.position);
    *produit = Scalaire(paume.avant, versLOeil);
    return *produit > SEUIL_DU_MENU;
}

static NkVec3f CentreDuBouton(const Pose& menu, int32 i) {
    float32 v = ECART_DES_BOUTONS * (float32)(1 - i);
    return menu.position + menu.haut * v + menu.avant * 0.004f;
}

static Pointage Pointer(const Pose& visee, const Pose& menu, bool menuVisible) {
    Pointage r;
    if (!menuVisible) {
        return r;
    }
    float32 d = Scalaire(visee.avant, menu.avant);
    if (std::fabs(d) < 0.0001f) {
        return r;
    }
    float32 t = Scalaire(menu.position - visee.position, menu.avant) / d;
    if (t <= 0.f || t > PORTEE_DU_RAYON) {
        return r;
    }
    r.touche = true;
    r.point = visee.position + visee.avant * t;
    for (int32 i = 0; i < BOUTONS; ++i) {
        NkVec3f ecart = r.point - CentreDuBouton(menu, i);
        float32 u = Scalaire(ecart, menu.droite);
        float32 v = Scalaire(ecart, menu.haut);
        if (std::fabs(u) <= BOUTON_L * 0.5f && std::fabs(v) <= BOUTON_H * 0.5f) {
            r.bouton = i;
        }
    }
    return r;
}

static void PaveOriente(NkRender3D* r3d, NkMeshSystem* meshes, const NkVec3f& centre,
                        const Pose& axes, const NkVec3f& taille, const NkVec3f& teinte) {
    NkDrawCall3D dc;
    dc.mesh = meshes->GetCube();
    NkMat4f m(1.f);
    NkVec3f x = axes.droite * taille.x;
    NkVec3f y = axes.haut * taille.y;
    NkVec3f z = axes.avant * taille.z;
    m.m00 = x.x;
    m.m01 = x.y;
    m.m02 = x.z;
    m.m10 = y.x;
    m.m11 = y.y;
    m.m12 = y.z;
    m.m20 = z.x;
    m.m21 = z.y;
    m.m22 = z.z;
    m.m30 = centre.x;
    m.m31 = centre.y;
    m.m32 = centre.z;
    dc.transform = m;
    NkVec3f moitie = {std::fabs(x.x) + std::fabs(y.x) + std::fabs(z.x),
                      std::fabs(x.y) + std::fabs(y.y) + std::fabs(z.y),
                      std::fabs(x.z) + std::fabs(y.z) + std::fabs(z.z)};
    moitie = moitie * 0.5f;
    dc.aabb = {centre - moitie, centre + moitie};
    dc.tint = teinte;
    dc.metallic = 0.f;
    dc.roughness = 0.7f;
    r3d->Submit(dc);
}

static void SoumettreLesMains(NkRender3D* r3d, NkMeshSystem* meshes, const Scene& s) {
    const NkVec3f peau = {0.80f, 0.60f, 0.48f};
    PaveOriente(r3d, meshes, s.paumeGauche.position, s.paumeGauche, {0.08f, 0.09f, 0.025f},
                peau);
    PaveOriente(r3d, meshes, s.paumeDroite.position, s.paumeDroite, {0.08f, 0.09f, 0.025f},
                peau);
}

static void SoumettreLeMenu(NkRender3D* r3d, NkMeshSystem* meshes, const Scene& s) {
    if (!s.menuVisible) {
        return;
    }
    PaveOriente(r3d, meshes, s.menu.position, s.menu, {0.15f, 0.12f, 0.004f},
                {0.06f, 0.08f, 0.14f});
    for (int32 i = 0; i < BOUTONS; ++i) {
        NkVec3f teinte = {0.20f, 0.45f, 0.70f};
        if (i == s.pointage.bouton) {
            teinte = {0.35f, 0.95f, 1.00f};
        }
        PaveOriente(r3d, meshes, CentreDuBouton(s.menu, i), s.menu, {BOUTON_L, BOUTON_H, 0.004f},
                    teinte);
    }
}

static void SoumettreLeRayon(NkRender3D* r3d, NkMeshSystem* meshes, const Scene& s) {
    float32 longueur = PORTEE_DU_RAYON;
    if (s.pointage.touche) {
        longueur = Scalaire(s.pointage.point - s.viseeDroite.position, s.viseeDroite.avant);
    }
    const NkVec3f rouge = {1.00f, 0.25f, 0.20f};
    for (float32 t = 0.f; t < longueur; t += PAS_DU_RAYON) {
        NkVec3f p = s.viseeDroite.position + s.viseeDroite.avant * t;
        Pave(r3d, meshes, p, {0.003f, 0.003f, 0.003f}, rouge, 0.5f);
    }
    if (s.pointage.touche) {
        Pave(r3d, meshes, s.pointage.point, {0.010f, 0.010f, 0.010f}, {1.f, 1.f, 1.f}, 0.5f);
    }
}

static void DessinerOeil(NkRenderer* r, NkICommandBuffer* cmd, const NkVec3f& oeil,
                         const Repere& repere, const Scene& s) {
    NkRender3D* r3d = r->GetRender3D();
    r->FlushGraphRebuilds();
    r3d->ResetFrame();
    NkMaterialCollection* materiaux = r->GetMaterialCollection();
    if (materiaux != nullptr) {
        materiaux->Upload();
    }
    NkCamera3DData cd;
    cd.position = oeil;
    cd.target = oeil + repere.avant;
    cd.up = repere.haut;
    cd.fovY = 90.f;
    cd.aspect = (float32)OEIL_L / (float32)OEIL_H;
    cd.nearPlane = 0.02f;
    cd.farPlane = 100.f;

    NkSceneContext sctx;
    sctx.camera = NkCamera3D(cd);
    sctx.time = 0.f;
    r3d->SetIBLStrength(0.35f);
    NkLightDesc soleil;
    soleil.type = NkLightType::NK_DIRECTIONAL;
    soleil.direction = {-0.3f, -1.f, -0.6f};
    soleil.color = {1.f, 0.96f, 0.88f};
    soleil.intensity = 3.f;
    soleil.castShadow = false;
    sctx.lights.PushBack(soleil);

    r3d->BeginScene(sctx);
    NkMeshSystem* meshes = r->GetMeshSystem();
    SoumettreLaSalle(r3d, meshes);
    SoumettreLesMains(r3d, meshes, s);
    SoumettreLeMenu(r3d, meshes, s);
    SoumettreLeRayon(r3d, meshes, s);
    NkRenderGraph* graphe = r->GetRenderGraph();
    if (graphe != nullptr) {
        graphe->Execute(cmd);
    }
}

static Pose PaumeGauche(uint64 trame, const NkVec3f& oeil) {
    const NkVec3f monde = {0.f, 1.f, 0.f};
    if (trame <= FIN_DU_POIGNET_TOURNE) {
        NkVec3f p = {-0.12f, 1.25f, 0.42f};
        return PoseVers(p, oeil - p, monde);
    }
    return PoseVers({-0.20f, 1.05f, 0.45f}, {0.f, -1.f, 0.f}, {0.f, 0.f, -1.f});
}

static NkVec3f CibleDeLaVisee(uint64 trame, const Pose& menu) {
    float32 tremblement = 0.002f * std::sin((float32)trame * 1.7f);
    float32 u = 0.f;
    float32 v = 0.f;
    if (trame <= 15) {
        u = 0.13f;
        v = 0.06f;
    } else if (trame <= 27) {
        v = ECART_DES_BOUTONS;
    } else if (trame <= FIN_DU_POIGNET_TOURNE) {
        v = 0.f;
    } else {
        u = 0.f;
        v = -0.02f;
    }
    return menu.position + menu.droite * (u + tremblement) + menu.haut * (v + tremblement);
}

static uint64 EnvU64(const char* nom, uint64 parDefaut) {
    const char* t = std::getenv(nom);
    if (t == nullptr || t[0] == '\0') {
        return parDefaut;
    }
    return (uint64)std::strtoull(t, nullptr, 10);
}

static bool Fermee() {
    bool fermee = false;
    NkEvent* ev = nullptr;
    while (NkEvents().PollEvent(ev)) {
        if (ev->As<NkWindowCloseEvent>() != nullptr) {
            fermee = true;
        }
    }
    return fermee;
}

static bool CreerLesYeux(Oeil yeux[2], NkIDevice* device, NkRenderer* rEcran) {
    for (int32 e = 0; e < 2; ++e) {
        NkOffscreenDesc od;
        od.width = OEIL_L;
        od.height = OEIL_H;
        od.hasDepth = true;
        od.hdr = false;
        od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
        od.readable = true;
        od.readback = true;
        od.name = e == 0 ? "Oeil_Gauche" : "Oeil_Droit";
        yeux[e].cible = rEcran->CreateOffscreen(od);
        NkRendererConfig cfg = NkRendererConfig::ForGame(device->GetApi(), OEIL_L, OEIL_H);
        cfg.Disable(NK_SS_RENDER2D);
        cfg.Disable(NK_SS_TEXT);
        cfg.Disable(NK_SS_OVERLAY);
        cfg.Enable(NK_SS_OFFSCREEN);
        yeux[e].rendu = NkRenderer::Create(device, cfg);
        if (yeux[e].cible == nullptr || yeux[e].rendu == nullptr) {
            return false;
        }
        if (!yeux[e].rendu->Initialize()) {
            return false;
        }
        yeux[e].rendu->SetRenderSizeOverride(OEIL_L, OEIL_H);
        yeux[e].rendu->SetBackgroundColor({0.05f, 0.06f, 0.09f, 1.f});
        NkTexHandle couleur = yeux[e].cible->GetColorResult();
        yeux[e].rendu->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(couleur));
    }
    return true;
}

static void Afficher(NkRenderer* rEcran, const Oeil yeux[2], uint32 largeur, uint32 hauteur) {
    NkRender2D* r2d = rEcran->GetRender2D();
    if (r2d == nullptr) {
        return;
    }
    float32 demi = (float32)largeur * 0.5f;
    r2d->Begin(rEcran->GetCmd(), largeur, hauteur);
    r2d->DrawImage(yeux[0].cible->GetColorResult(), {0.f, 0.f, demi, (float32)hauteur});
    r2d->DrawImage(yeux[1].cible->GetColorResult(), {demi, 0.f, demi, (float32)hauteur});
    r2d->End();
}

static void CapturerSiDemande(NkIDevice* device, const Oeil& oeil, uint64 trame,
                              uint64 trameVoulue, const char* chemin) {
    if (trameVoulue == 0 || trame != trameVoulue) {
        return;
    }
    device->WaitIdle();
    bool ok = oeil.cible->Capture(chemin);
    std::printf("[menu] capture de l'oeil gauche trame %llu -> %s (%s)\n",
                (unsigned long long)trame, chemin, ok ? "ok" : "echec");
}

int nkmain(const NkEntryState&) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    uint64 trameOuvert = EnvU64("MENU_CAPTURE_OUVERT", 0);
    uint64 trameRange = EnvU64("MENU_CAPTURE_RANGE", 0);
    uint64 trameDeSortie = EnvU64("MENU_SORTIE", 0);

    NkWindowConfig cfg;
    cfg.title = "Ma salle - le menu qu'on porte au poignet";
    cfg.width = 1280;
    cfg.height = 720;
    cfg.centered = true;
    cfg.vsync = true;
    NkWindow fenetre(cfg);
    if (!fenetre.IsValid()) {
        return 1;
    }
    NkDeviceInitInfo devInit{};
    devInit.surface = fenetre.GetSurfaceDesc();
    devInit.width = fenetre.GetSize().x;
    devInit.height = fenetre.GetSize().y;
    NkIDevice* device = NkDeviceFactory::CreateAutoDetect(devInit);
    if (device == nullptr) {
        return 1;
    }
    NkRendererConfig cfgEcran = NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height);
    cfgEcran.Enable(NK_SS_OFFSCREEN);
    NkRenderer* rEcran = NkRenderer::Create(device, cfgEcran);
    if (rEcran == nullptr || !rEcran->Initialize()) {
        NkDeviceFactory::Destroy(device);
        return 1;
    }
    Oeil yeux[2];
    if (!CreerLesYeux(yeux, device, rEcran)) {
        return 1;
    }

    const Tete tete;
    Repere repere = RepereDeLaTete(tete);
    Scene s;
    int32 boutonPrecedent = -1;
    bool menuPrecedent = false;
    uint64 trame = 0;
    while (fenetre.IsOpen() && !Fermee()) {
        ++trame;
        s.paumeGauche = PaumeGauche(trame, tete.position);
        s.menu = MenuSurLaPaume(s.paumeGauche);
        float32 produit = 0.f;
        s.menuVisible = PaumeVersLeVisage(s.paumeGauche, tete.position, &produit);
        NkVec3f origine = {0.15f, 1.22f, 0.50f};
        s.viseeDroite = PoseVers(origine, CibleDeLaVisee(trame, s.menu) - origine, {0.f, 1.f, 0.f});
        s.paumeDroite = Composer(s.viseeDroite, Tangage(-INCLINAISON_DE_LA_PAUME));
        s.pointage = Pointer(s.viseeDroite, s.menu, s.menuVisible);

        if (s.menuVisible != menuPrecedent) {
            std::printf("[menu] trame %llu : produit scalaire %.2f -> menu %s\n",
                        (unsigned long long)trame, produit, s.menuVisible ? "ouvert" : "range");
            menuPrecedent = s.menuVisible;
        }
        if (s.pointage.bouton != boutonPrecedent) {
            if (s.pointage.bouton >= 0) {
                std::printf("[menu] trame %llu : le rayon de visee entre sur le bouton %d, "
                            "vibration de 15 ms\n",
                            (unsigned long long)trame, s.pointage.bouton + 1);
            }
            boutonPrecedent = s.pointage.bouton;
        }
        if (trame == FIN_DU_POIGNET_TOURNE) {
            Pointage paume = Pointer(s.paumeDroite, s.menu, s.menuVisible);
            NkVec3f versLePoint = s.pointage.point - s.paumeDroite.position;
            float32 t = Scalaire(versLePoint, s.paumeDroite.avant);
            NkVec3f ecart = versLePoint - s.paumeDroite.avant * t;
            std::printf("[menu] trame %llu : visee sur le bouton %d ; le rayon de la paume passe "
                        "a %.1f cm du point vise et touche le bouton %d (0 = aucun)\n",
                        (unsigned long long)trame, s.pointage.bouton + 1,
                        std::sqrt(Scalaire(ecart, ecart)) * 100.f, paume.bouton + 1);
        }

        if (rEcran->BeginFrame()) {
            NkICommandBuffer* cmd = rEcran->GetCmd();
            for (int32 e = 0; e < 2; ++e) {
                float32 cote = ECART_DES_YEUX * (e == 0 ? -0.5f : 0.5f);
                DessinerOeil(yeux[e].rendu, cmd, tete.position + repere.droite * cote, repere, s);
            }
            Afficher(rEcran, yeux, devInit.width, devInit.height);
            rEcran->Present();
            rEcran->EndFrame();
        }
        CapturerSiDemande(device, yeux[0], trame, trameOuvert, "ouvert.png");
        CapturerSiDemande(device, yeux[0], trame, trameRange, "range.png");
        if (trameDeSortie != 0 && trame >= trameDeSortie) {
            break;
        }
    }

    device->WaitIdle();
    for (int32 e = 0; e < 2; ++e) {
        NkRenderer::Destroy(yeux[e].rendu);
    }
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    return 0;
}
