#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkKeyboardEvent.h"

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

#include <chrono>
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
const uint32 OEIL_L = 640;
const uint32 OEIL_H = 720;
const float32 VITESSE = 2.5f;
const float32 VITESSE_DE_ROTATION = 90.f;
const float32 VITESSE_DU_REGARD = 60.f;
const float32 PAS = 1.f / 72.f;
const float32 PAS_MAXIMUM = 0.25f;
const float32 SOL_MINIMUM = 0.1f;
const float32 PORTEE_DU_SAUT = 6.f;
const float32 MARGE_AUX_MURS = 0.30f;
const float32 DUREE_DU_FONDU = 0.08f;
const float32 DUREE_DE_LA_VIGNETTE = 0.25f;
const float32 VIGNETTE_MAXIMUM = 0.85f;
const float32 BANDE_DE_VIGNETTE = 0.28f;

enum class Deplacement {
    TELEPORTATION,
    CONTINU
};

enum class Rotation {
    CRANS,
    CONTINUE
};

struct Reglages {
    Deplacement deplacement = Deplacement::TELEPORTATION;
    Rotation rotation = Rotation::CRANS;
    int32 angleDesCrans = 30;
    bool vignettage = true;
};

struct Oeil {
    NkOffscreenTarget* cible = nullptr;
    NkRenderer* rendu = nullptr;
};

struct Tete {
    NkVec3f position = {0.f, 1.70f, 1.50f};
    float32 lacet = 0.f;
    float32 tangage = -20.f;
    float32 roulis = 0.f;
};

struct Repere {
    NkVec3f avant;
    NkVec3f droite;
    NkVec3f haut;
};

struct Locomotion {
    NkVec3f decalage = {0.f, 0.f, 0.f};
    float32 lacet = 0.f;
};

struct Commandes {
    bool avant = false;
    bool arriere = false;
    bool gauche = false;
    bool droite = false;
    bool tourneGauche = false;
    bool tourneDroite = false;
    bool regardHaut = false;
    bool regardBas = false;
    bool saut = false;
    bool arret = false;
};

struct Transition {
    float32 fondu = 0.f;
    int32 phase = 0;
    float32 vignette = 0.f;
    bool arme = true;
    NkVec3f cible = {0.f, 0.f, 0.f};
    bool viseValide = false;
};

static uint64 EnvU64(const char* nom, uint64 parDefaut) {
    const char* t = std::getenv(nom);
    if (t == nullptr || t[0] == '\0') {
        return parDefaut;
    }
    return (uint64)std::strtoull(t, nullptr, 10);
}

static int32 Choisir(const char* question, const char* const* options, int32 nombre,
                     int32 defaut) {
    std::printf("\n%s\n", question);
    for (int32 i = 0; i < nombre; ++i) {
        const char* marque = "";
        if (i == defaut) {
            marque = "  (par defaut)";
        }
        std::printf("  %d. %s%s\n", i + 1, options[i], marque);
    }
    std::printf("Votre choix (Entree = par defaut) : ");
    char ligne[32] = {};
    if (std::fgets(ligne, sizeof(ligne), stdin) == nullptr) {
        std::printf("\n");
        return defaut;
    }
    int32 c = std::atoi(ligne);
    if (c < 1 || c > nombre) {
        return defaut;
    }
    return c - 1;
}

static void DecrireLesReglages(const Reglages& r) {
    const char* deplacement = "teleportation (touche T)";
    if (r.deplacement == Deplacement::CONTINU) {
        deplacement = "marche continue (fleches)";
    }
    const char* rotation = "par crans (J et L)";
    if (r.rotation == Rotation::CONTINUE) {
        rotation = "continue (J et L)";
    }
    const char* vignettage = "actif";
    if (!r.vignettage) {
        vignettage = "coupe";
    }
    std::printf("[reglages] deplacement : %s\n", deplacement);
    std::printf("[reglages] rotation : %s\n", rotation);
    std::printf("[reglages] angle des crans : %d degres\n", r.angleDesCrans);
    std::printf("[reglages] vignettage : %s\n", vignettage);
}

static Reglages ProposerLesReglages() {
    Reglages r;
    if (EnvU64("REGLAGES_PAR_DEFAUT", 0) != 0) {
        DecrireLesReglages(r);
        return r;
    }
    std::printf("=== Avant de commencer : vos reglages de confort ===\n");
    std::printf("Vous pouvez arreter a tout moment avec Echap, sans avoir a vous justifier.\n");
    const char* deplacements[] = {"Teleportation (viser le sol, touche T)",
                                  "Marche continue (fleches)"};
    if (Choisir("Deplacement :", deplacements, 2, 0) == 1) {
        r.deplacement = Deplacement::CONTINU;
    }
    const char* rotations[] = {"Par crans (touches J et L)", "Continue (touches J et L)"};
    if (Choisir("Rotation :", rotations, 2, 0) == 1) {
        r.rotation = Rotation::CONTINUE;
    }
    const char* angles[] = {"15 degres", "30 degres", "45 degres"};
    r.angleDesCrans = 15 * (Choisir("Angle des crans :", angles, 3, 1) + 1);
    const char* vignettages[] = {"Vignettage actif pendant le mouvement", "Pas de vignettage"};
    if (Choisir("Vignettage :", vignettages, 2, 0) == 1) {
        r.vignettage = false;
    }
    std::printf("\n");
    DecrireLesReglages(r);
    std::printf("Regard : I et K. Arret : Echap. Bonne visite.\n");
    return r;
}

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

static void SoumettreLeCarrelage(NkRender3D* r3d, NkMeshSystem* meshes) {
    const NkVec3f sombre = {0.22f, 0.21f, 0.20f};
    for (int32 i = 0; i < 8; ++i) {
        for (int32 j = 0; j < 8; ++j) {
            if ((i + j) % 2 == 1) {
                continue;
            }
            float32 x = -DEMI + 0.25f + 0.5f * (float32)i;
            float32 z = -DEMI + 0.25f + 0.5f * (float32)j;
            Pave(r3d, meshes, {x, 0.005f, z}, {0.5f, 0.01f, 0.5f}, sombre, 1.f);
        }
    }
}

static void SoumettreLaSalle(NkRender3D* r3d, NkMeshSystem* meshes) {
    const NkVec3f grisMur = {0.72f, 0.70f, 0.66f};
    const NkVec3f bois = {0.55f, 0.38f, 0.22f};
    const NkVec3f vitre = {0.75f, 0.85f, 0.92f};
    const float32 yMur = PLAFOND * 0.5f;
    const float32 bord = DEMI + MUR * 0.5f;

    SoumettreLeSol(r3d, meshes);
    SoumettreLeCarrelage(r3d, meshes);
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

static float32 Borner(float32 v, float32 bas, float32 haut) {
    if (v < bas) {
        return bas;
    }
    if (v > haut) {
        return haut;
    }
    return v;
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

static NkVec3f TournerAutourDeY(const NkVec3f& v, float32 degres) {
    float32 c = std::cos(Radians(degres));
    float32 s = std::sin(Radians(degres));
    return {v.x * c + v.z * s, v.y, -v.x * s + v.z * c};
}

static Tete TeteDansLeMonde(const Tete& suivie, const Locomotion& loco) {
    Tete t = suivie;
    t.position = suivie.position + loco.decalage;
    t.lacet = suivie.lacet + loco.lacet;
    return t;
}

static NkVec3f MainDansLeMonde(const Tete& suivie, const Locomotion& loco) {
    NkVec3f depuisLaTete = {0.25f, -0.45f, -0.35f};
    return suivie.position + loco.decalage + TournerAutourDeY(depuisLaTete, loco.lacet);
}

static float32 BornerLePas(float32 pas) {
    if (pas < 0.f || pas > PAS_MAXIMUM) {
        return PAS;
    }
    return pas;
}

static void Avancer(Locomotion& loco, const Tete& vue, float32 mx, float32 my, float32 pas) {
    Repere r = RepereDeLaTete(vue);
    NkVec3f avant = r.avant;
    avant.y = 0.f;
    float32 longueur = std::sqrt(avant.x * avant.x + avant.z * avant.z);
    if (longueur <= SOL_MINIMUM) {
        return;
    }
    avant = avant * (1.f / longueur);
    NkVec3f droite = {-avant.z, 0.f, avant.x};
    loco.decalage = loco.decalage + (avant * my + droite * mx) * (VITESSE * pas);
}

static bool Tourner(Locomotion& loco, Transition& tr, const Reglages& reglages, float32 axe,
                    float32 pas) {
    if (reglages.rotation == Rotation::CONTINUE) {
        loco.lacet -= axe * VITESSE_DE_ROTATION * pas;
        return axe != 0.f;
    }
    if (axe == 0.f) {
        tr.arme = true;
        return false;
    }
    if (tr.arme) {
        loco.lacet -= axe * (float32)reglages.angleDesCrans;
        tr.arme = false;
        std::printf("[reglages] cran : lacet %.0f degres\n", loco.lacet);
    }
    return false;
}

static void Viser(Transition& tr, const Tete& vue) {
    Repere r = RepereDeLaTete(vue);
    tr.viseValide = false;
    NkVec3f point = vue.position + r.avant * PORTEE_DU_SAUT;
    if (r.avant.y < -0.05f) {
        float32 k = -vue.position.y / r.avant.y;
        if (k <= PORTEE_DU_SAUT) {
            point = vue.position + r.avant * k;
        }
    }
    float32 aplati = std::sqrt(r.avant.x * r.avant.x + r.avant.z * r.avant.z);
    if (aplati <= SOL_MINIMUM) {
        return;
    }
    float32 limite = DEMI - MARGE_AUX_MURS;
    tr.cible = {Borner(point.x, -limite, limite), 0.f, Borner(point.z, -limite, limite)};
    tr.viseValide = true;
}

static void Teleporter(Locomotion& loco, Transition& tr, const Tete& vue, bool demande,
                       float32 pas) {
    if (demande && tr.viseValide && tr.phase == 0) {
        tr.phase = 1;
    }
    if (tr.phase == 1) {
        tr.fondu += pas / DUREE_DU_FONDU;
        if (tr.fondu >= 1.f) {
            tr.fondu = 1.f;
            loco.decalage.x += tr.cible.x - vue.position.x;
            loco.decalage.z += tr.cible.z - vue.position.z;
            tr.phase = 2;
            std::printf("[reglages] saut vers %.2f %.2f\n", tr.cible.x, tr.cible.z);
        }
        return;
    }
    if (tr.phase == 2) {
        tr.fondu -= pas / DUREE_DU_FONDU;
        if (tr.fondu <= 0.f) {
            tr.fondu = 0.f;
            tr.phase = 0;
        }
    }
}

static void Vignetter(Transition& tr, const Reglages& reglages, bool bouge, float32 pas) {
    float32 cible = 0.f;
    if (reglages.vignettage && bouge) {
        cible = 1.f;
    }
    float32 sens = 0.f;
    if (cible > tr.vignette) {
        sens = 1.f;
    }
    if (cible < tr.vignette) {
        sens = -1.f;
    }
    tr.vignette = Borner(tr.vignette + sens * pas / DUREE_DE_LA_VIGNETTE, 0.f, 1.f);
}

static void DessinerOeil(NkRenderer* r, NkICommandBuffer* cmd, const NkVec3f& oeil,
                         const Repere& repere, const NkVec3f& main, const Transition& tr) {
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
    cd.nearPlane = 0.05f;
    cd.farPlane = 100.f;

    NkSceneContext sctx;
    sctx.camera = NkCamera3D(cd);
    sctx.time = 0.f;
    r3d->SetIBLStrength(0.35f);
    NkLightDesc soleil;
    soleil.type = NkLightType::NK_DIRECTIONAL;
    soleil.direction = {-0.5f, -1.f, -0.35f};
    soleil.color = {1.f, 0.96f, 0.88f};
    soleil.intensity = 3.f;
    soleil.castShadow = false;
    sctx.lights.PushBack(soleil);

    r3d->BeginScene(sctx);
    NkMeshSystem* meshes = r->GetMeshSystem();
    SoumettreLaSalle(r3d, meshes);
    Pave(r3d, meshes, main, {0.06f, 0.06f, 0.14f}, {0.20f, 0.90f, 1.00f}, 0.5f);
    if (tr.viseValide) {
        Pave(r3d, meshes, {tr.cible.x, 0.02f, tr.cible.z}, {0.30f, 0.02f, 0.30f},
             {0.20f, 0.90f, 1.00f}, 0.5f);
    }
    NkRenderGraph* graphe = r->GetRenderGraph();
    if (graphe != nullptr) {
        graphe->Execute(cmd);
    }
}

static void Lire(Commandes& c, NkKey touche, bool enfoncee) {
    if (touche == NkKey::NK_UP) {
        c.avant = enfoncee;
    }
    if (touche == NkKey::NK_DOWN) {
        c.arriere = enfoncee;
    }
    if (touche == NkKey::NK_LEFT) {
        c.gauche = enfoncee;
    }
    if (touche == NkKey::NK_RIGHT) {
        c.droite = enfoncee;
    }
    if (touche == NkKey::NK_J) {
        c.tourneGauche = enfoncee;
    }
    if (touche == NkKey::NK_L) {
        c.tourneDroite = enfoncee;
    }
    if (touche == NkKey::NK_I) {
        c.regardHaut = enfoncee;
    }
    if (touche == NkKey::NK_K) {
        c.regardBas = enfoncee;
    }
    if (touche == NkKey::NK_T && enfoncee) {
        c.saut = true;
    }
    if (touche == NkKey::NK_ESCAPE && enfoncee) {
        c.arret = true;
    }
}

static void LireLesEvenements(Commandes& c) {
    NkEvent* ev = nullptr;
    while (NkEvents().PollEvent(ev)) {
        if (ev->As<NkWindowCloseEvent>() != nullptr) {
            c.arret = true;
        }
        NkKeyPressEvent* appui = ev->As<NkKeyPressEvent>();
        if (appui != nullptr) {
            Lire(c, appui->GetKey(), true);
        }
        NkKeyReleaseEvent* relache = ev->As<NkKeyReleaseEvent>();
        if (relache != nullptr) {
            Lire(c, relache->GetKey(), false);
        }
    }
}

static uint32 Tirer(uint32& graine, uint32 nombre) {
    graine = graine * 1664525u + 1013904223u;
    return (graine >> 16) % nombre;
}

static void Scenario(Commandes& c, uint32& graine, uint64 trame) {
    if (trame % 36 != 1) {
        c.saut = false;
        return;
    }
    Commandes vide;
    c = vide;
    uint32 geste = Tirer(graine, 8);
    c.avant = geste == 0 || geste == 1;
    c.droite = geste == 2;
    c.tourneGauche = geste == 3;
    c.tourneDroite = geste == 4;
    c.saut = geste == 5;
    c.regardBas = geste == 6;
    c.regardHaut = geste == 7;
}

struct Bilan {
    int32 crans = 0;
    int32 sauts = 0;
    float32 metres = 0.f;
    float32 degres = 0.f;
    float32 secondesDeVignette = 0.f;
};

static float32 Axe(bool negatif, bool positif) {
    float32 a = 0.f;
    if (negatif) {
        a -= 1.f;
    }
    if (positif) {
        a += 1.f;
    }
    return a;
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

static void DessinerLaVignette(NkRender2D* r2d, float32 x, float32 l, float32 h,
                               float32 force) {
    NkVec4f noir = {0.f, 0.f, 0.f, force * VIGNETTE_MAXIMUM};
    NkVec4f vide = {0.f, 0.f, 0.f, 0.f};
    float32 bx = l * BANDE_DE_VIGNETTE;
    float32 by = h * BANDE_DE_VIGNETTE;
    r2d->FillRectGradH({x, 0.f, bx, h}, noir, vide);
    r2d->FillRectGradH({x + l - bx, 0.f, bx, h}, vide, noir);
    r2d->FillRectGradV({x, 0.f, l, by}, noir, vide);
    r2d->FillRectGradV({x, h - by, l, by}, vide, noir);
}

static void Afficher(NkRenderer* rEcran, const Oeil yeux[2], uint32 largeur, uint32 hauteur,
                     const Transition& tr) {
    NkRender2D* r2d = rEcran->GetRender2D();
    if (r2d == nullptr) {
        return;
    }
    float32 demi = (float32)largeur * 0.5f;
    float32 h = (float32)hauteur;
    r2d->Begin(rEcran->GetCmd(), largeur, hauteur);
    r2d->DrawImage(yeux[0].cible->GetColorResult(), {0.f, 0.f, demi, h});
    r2d->DrawImage(yeux[1].cible->GetColorResult(), {demi, 0.f, demi, h});
    if (tr.vignette > 0.f) {
        DessinerLaVignette(r2d, 0.f, demi, h, tr.vignette);
        DessinerLaVignette(r2d, demi, demi, h, tr.vignette);
    }
    if (tr.fondu > 0.f) {
        r2d->FillRect({0.f, 0.f, (float32)largeur, h}, {0.f, 0.f, 0.f, tr.fondu});
    }
    r2d->End();
}

int nkmain(const NkEntryState&) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const Reglages reglages = ProposerLesReglages();
    uint32 graine = (uint32)EnvU64("REGLAGES_SCENARIO", 0);
    bool scenario = graine != 0;
    uint64 trameDeCapture = EnvU64("REGLAGES_CAPTURE", 0);
    uint64 trameDeSortie = EnvU64("REGLAGES_SORTIE", 0);
    const char* cheminCapture = std::getenv("REGLAGES_CAPTURE_PATH");
    if (cheminCapture == nullptr || cheminCapture[0] == '\0') {
        cheminCapture = "capture.png";
    }

    NkWindowConfig cfg;
    cfg.title = "Ma salle - faire essayer a quelqu'un d'autre";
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

    Tete tete;
    Locomotion loco;
    Transition tr;
    Commandes cmdes;
    Bilan bilan;
    uint64 trame = 0;
    auto debut = std::chrono::steady_clock::now();
    auto avant = debut;
    while (fenetre.IsOpen()) {
        ++trame;
        LireLesEvenements(cmdes);
        if (scenario) {
            Scenario(cmdes, graine, trame);
        }
        if (cmdes.arret) {
            break;
        }
        auto maintenant = std::chrono::steady_clock::now();
        float32 mesure = std::chrono::duration<float32>(maintenant - avant).count();
        avant = maintenant;
        float32 pas = BornerLePas(mesure);
        if (scenario) {
            pas = PAS;
        }

        float32 regard = Axe(cmdes.regardBas, cmdes.regardHaut);
        tete.tangage = Borner(tete.tangage + regard * VITESSE_DU_REGARD * pas, -80.f, 80.f);
        float32 axe = Axe(cmdes.tourneGauche, cmdes.tourneDroite);
        Locomotion precedente = loco;
        bool bouge = Tourner(loco, tr, reglages, axe, pas);
        Tete vue = TeteDansLeMonde(tete, loco);
        if (reglages.deplacement == Deplacement::CONTINU) {
            float32 mx = Axe(cmdes.gauche, cmdes.droite);
            float32 my = Axe(cmdes.arriere, cmdes.avant);
            if (mx != 0.f || my != 0.f) {
                bouge = true;
            }
            Avancer(loco, vue, mx, my, pas);
        } else {
            Viser(tr, vue);
            Teleporter(loco, tr, vue, cmdes.saut, pas);
        }
        cmdes.saut = false;
        Vignetter(tr, reglages, bouge, pas);
        NkVec3f ecart = loco.decalage - precedente.decalage;
        bilan.metres += std::sqrt(ecart.x * ecart.x + ecart.z * ecart.z);
        bilan.degres += std::fabs(loco.lacet - precedente.lacet);
        if (tr.phase == 2 && tr.fondu == 1.f) {
            bilan.sauts += 1;
        }
        if (reglages.rotation == Rotation::CRANS && loco.lacet != precedente.lacet) {
            bilan.crans += 1;
        }
        if (tr.vignette > 0.5f) {
            bilan.secondesDeVignette += pas;
        }

        vue = TeteDansLeMonde(tete, loco);
        Repere repere = RepereDeLaTete(vue);
        NkVec3f main = MainDansLeMonde(tete, loco);
        if (rEcran->BeginFrame()) {
            NkICommandBuffer* cmd = rEcran->GetCmd();
            for (int32 e = 0; e < 2; ++e) {
                float32 cote = ECART_DES_YEUX * (e == 0 ? -0.5f : 0.5f);
                NkVec3f oeil = vue.position + repere.droite * cote;
                DessinerOeil(yeux[e].rendu, cmd, oeil, repere, main, tr);
            }
            Afficher(rEcran, yeux, devInit.width, devInit.height, tr);
            rEcran->Present();
            rEcran->EndFrame();
        }

        if (scenario && trame % 72 == 0) {
            std::printf("[reglages] trame %llu : tete %.2f %.2f %.2f, lacet %.0f, "
                        "vignette %.2f, fondu %.2f\n",
                        (unsigned long long)trame, vue.position.x, vue.position.y,
                        vue.position.z, vue.lacet, tr.vignette, tr.fondu);
        }
        if (trameDeCapture != 0 && trame == trameDeCapture) {
            device->WaitIdle();
            bool ok = yeux[0].cible->Capture(cheminCapture);
            std::printf("[reglages] capture trame %llu -> %s (%s)\n",
                        (unsigned long long)trame, cheminCapture, ok ? "ok" : "echec");
        }
        if (trameDeSortie != 0 && trame >= trameDeSortie) {
            break;
        }
    }

    float32 duree = std::chrono::duration<float32>(std::chrono::steady_clock::now() - debut)
                        .count();
    int32 minutes = (int32)(duree / 60.f);
    int32 secondes = (int32)duree - minutes * 60;
    std::printf("\n[reglages] duree de l'essai : %d min %02d s\n", minutes, secondes);
    DecrireLesReglages(reglages);
    std::printf("[reglages] bilan : %d crans, %d sauts, %.2f m parcourus, %.0f degres tournes, "
                "vignette fermee %.1f s\n",
                bilan.crans, bilan.sauts, bilan.metres, bilan.degres,
                bilan.secondesDeVignette);

    device->WaitIdle();
    for (int32 e = 0; e < 2; ++e) {
        NkRenderer::Destroy(yeux[e].rendu);
    }
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    return 0;
}
