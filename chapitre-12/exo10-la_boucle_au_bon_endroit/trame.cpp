#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKTime/NkChrono.h"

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

const NkVec3f OEIL = {0.30f, 1.70f, 1.20f};
const float32 ECART_DES_YEUX = 0.063f;
const uint32 OEIL_L = 560;
const uint32 OEIL_H = 616;
const float64 PERIODE = 1.0 / 72.0;
const long long PAS_US = 13888;
const long long VITESSE_MM_S = 1000;
const float32 DEPART_X = -1.20f;
const uint64 TRAMES_RELEVEES = 20;

struct Oeil {
    NkOffscreenTarget* cible = nullptr;
    NkRenderer* rendu = nullptr;
};

struct Scene {
    long long positionNm = 0;
    int misesAJour = 0;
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

static void MettreAJourLaScene(Scene& scene, long long pasUs) {
    scene.positionNm += VITESSE_MM_S * pasUs;
    scene.misesAJour += 1;
}

static void SoumettreLeMobile(NkRender3D* r3d, NkMeshSystem* meshes, const Scene& scene,
                              uint64 trame) {
    float32 x = DEPART_X + (float32)scene.positionNm * 1e-9f;
    Pave(r3d, meshes, {x, 0.87f, -0.40f}, {0.20f, 0.20f, 0.20f}, {0.90f, 0.15f, 0.12f}, 0.5f);
    long long attenduNm = VITESSE_MM_S * PAS_US * (long long)trame;
    float32 xAttendu = DEPART_X + (float32)attenduNm * 1e-9f;
    Pave(r3d, meshes, {xAttendu, 0.76f, -0.40f}, {0.04f, 0.02f, 0.50f}, {0.15f, 0.80f, 0.25f},
         0.5f);
    Pave(r3d, meshes, {DEPART_X, 0.76f, -0.40f}, {0.04f, 0.02f, 0.50f}, {0.20f, 0.20f, 0.20f},
         0.5f);
    Pave(r3d, meshes, {0.f, 0.375f, -0.40f}, {3.20f, 0.75f, 0.60f}, {0.45f, 0.45f, 0.48f}, 0.9f);
}

static void DessinerOeil(NkRenderer* r, NkICommandBuffer* cmd, int32 oeil, const Scene& scene,
                         uint64 trame) {
    NkRender3D* r3d = r->GetRender3D();
    r->FlushGraphRebuilds();
    r3d->ResetFrame();
    NkMaterialCollection* materiaux = r->GetMaterialCollection();
    if (materiaux != nullptr) {
        materiaux->Upload();
    }
    float32 decalage = ECART_DES_YEUX * (oeil == 0 ? -0.5f : 0.5f);
    NkCamera3DData cd;
    cd.position = {OEIL.x + decalage, OEIL.y, OEIL.z};
    cd.target = {OEIL.x + decalage, OEIL.y - 0.45f, OEIL.z - 1.f};
    cd.up = {0.f, 1.f, 0.f};
    cd.fovY = 90.f;
    cd.aspect = (float32)OEIL_L / (float32)OEIL_H;
    cd.nearPlane = 0.05f;
    cd.farPlane = 100.f;

    NkSceneContext sctx;
    sctx.camera = NkCamera3D(cd);
    sctx.time = (float32)trame / 72.f;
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
    SoumettreLeMobile(r3d, meshes, scene, trame);
    NkRenderGraph* graphe = r->GetRenderGraph();
    if (graphe != nullptr) {
        graphe->Execute(cmd);
    }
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
        cfg.postProcess.ssao = false;
        yeux[e].rendu = NkRenderer::Create(device, cfg);
        if (yeux[e].cible == nullptr || yeux[e].rendu == nullptr) {
            return false;
        }
        if (!yeux[e].rendu->Initialize()) {
            return false;
        }
        yeux[e].rendu->SetRenderSizeOverride(OEIL_L, OEIL_H);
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

int nkmain(const NkEntryState&) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    uint64 trameDeCapture = EnvU64("TRAME_CAPTURE", 0);
    uint64 trameDeSortie = EnvU64("TRAME_SORTIE", 0);
    const char* cheminCapture = std::getenv("TRAME_CAPTURE_PATH");
    if (cheminCapture == nullptr || cheminCapture[0] == '\0') {
        cheminCapture = "capture.png";
    }
    const char* cheminReleve = std::getenv("TRAME_RELEVE");
    if (cheminReleve == nullptr || cheminReleve[0] == '\0') {
        cheminReleve = "releve.txt";
    }

    NkWindowConfig cfg;
    cfg.title = "Ma salle - la boucle des deux yeux";
    cfg.width = 1280;
    cfg.height = 720;
    cfg.centered = true;
    cfg.vsync = false;
    NkWindow fenetre(cfg);
    if (!fenetre.IsValid()) {
        return 1;
    }
    NkDeviceInitInfo devInit{};
    devInit.surface = fenetre.GetSurfaceDesc();
    devInit.width = fenetre.GetSize().x;
    devInit.height = fenetre.GetSize().y;
    devInit.context.dx11.vsync = false;
    devInit.context.opengl.swapInterval = NkGLSwapInterval::NK_GL_SWAP_IMMEDIATE;
    NkIDevice* device = NkDeviceFactory::CreateAutoDetect(devInit);
    if (device == nullptr) {
        return 1;
    }
    NkRendererConfig cfgEcran = NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height);
    cfgEcran.Enable(NK_SS_OFFSCREEN);
    cfgEcran.vsync = false;
    NkRenderer* rEcran = NkRenderer::Create(device, cfgEcran);
    if (rEcran == nullptr || !rEcran->Initialize()) {
        NkDeviceFactory::Destroy(device);
        return 1;
    }
    Oeil yeux[2];
    if (!CreerLesYeux(yeux, device, rEcran)) {
        return 1;
    }
    std::FILE* releve = std::fopen(cheminReleve, "w");

    Scene scene;
    NkChrono horloge;
    float64 prochaine = 0.0;
    uint64 trame = 0;
    while (fenetre.IsOpen() && !Fermee()) {
        ++trame;
        while (horloge.Elapsed().seconds < prochaine) {
        }
        prochaine = prochaine + PERIODE;
        if (prochaine < horloge.Elapsed().seconds) {
            prochaine = horloge.Elapsed().seconds;
        }
        NkChrono cpu;
        if (!rEcran->BeginFrame()) {
            continue;
        }
        NkICommandBuffer* cmd = rEcran->GetCmd();
        scene.misesAJour = 0;

        // Version fautive : la boucle des deux yeux autour de tout, mise a jour de
        // la scene comprise (avant.txt, avant.png). La scene avance deux fois par
        // trame : scene vaut 2 et l'objet va deux fois trop vite.
        //
        // for (int32 e = 0; e < 2; ++e) {
        //     MettreAJourLaScene(scene, PAS_US);
        //     DessinerOeil(yeux[e].rendu, cmd, e, scene, trame);
        // }

        MettreAJourLaScene(scene, PAS_US);
        for (int32 e = 0; e < 2; ++e) {
            DessinerOeil(yeux[e].rendu, cmd, e, scene, trame);
        }

        Afficher(rEcran, yeux, devInit.width, devInit.height);
        float64 cpuUs = cpu.Elapsed().microseconds;
        NkChrono gpu;
        rEcran->Present();
        rEcran->EndFrame();
        device->WaitIdle();
        float64 gpuUs = gpu.Elapsed().microseconds;

        if (releve != nullptr && trame <= TRAMES_RELEVEES) {
            std::fprintf(releve,
                         "trame : %llu, gpu : %lld, cpu : %lld, scene : %d, position : %lld\n",
                         (unsigned long long)trame, (long long)gpuUs, (long long)cpuUs,
                         scene.misesAJour, scene.positionNm / 1000000);
        }
        if (trameDeCapture != 0 && trame == trameDeCapture) {
            device->WaitIdle();
            bool ok = yeux[0].cible->Capture(cheminCapture);
            std::printf("[trame] capture trame %llu -> %s (%s), position %lld mm\n",
                        (unsigned long long)trame, cheminCapture, ok ? "ok" : "echec",
                        scene.positionNm / 1000000);
        }
        if (trameDeSortie != 0 && trame >= trameDeSortie) {
            break;
        }
    }

    if (releve != nullptr) {
        std::fclose(releve);
    }
    device->WaitIdle();
    for (int32 e = 0; e < 2; ++e) {
        NkRenderer::Destroy(yeux[e].rendu);
    }
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    return 0;
}
