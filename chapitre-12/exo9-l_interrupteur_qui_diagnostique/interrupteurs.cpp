#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkKeyboardEvent.h"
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
const uint32 VUE_L = 1440;
const uint32 VUE_H = 1584;

struct Interrupteurs {
    bool ombres = true;
    bool post = true;
    bool occlusion = true;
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

static void Dessiner(NkRenderer* r, NkICommandBuffer* cmd, float32 aspect, bool ombres) {
    NkRender3D* r3d = r->GetRender3D();
    r->FlushGraphRebuilds();
    r3d->ResetFrame();
    NkMaterialCollection* materiaux = r->GetMaterialCollection();
    if (materiaux != nullptr) {
        materiaux->Upload();
    }
    NkCamera3DData cd;
    cd.position = OEIL;
    cd.target = {OEIL.x, OEIL.y - 0.25f, OEIL.z - 1.f};
    cd.up = {0.f, 1.f, 0.f};
    cd.fovY = 90.f;
    cd.aspect = aspect;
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
    soleil.castShadow = ombres;
    sctx.lights.PushBack(soleil);

    r3d->BeginScene(sctx);
    SoumettreLaSalle(r3d, r->GetMeshSystem());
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

static void Annoncer(const Interrupteurs& inter) {
    std::printf("[interrupteurs] ombres %s, post-traitement %s, occlusion ambiante %s\n",
                inter.ombres ? "ON" : "OFF", inter.post ? "ON" : "OFF",
                inter.occlusion ? "ON" : "OFF");
}

static bool Evenements(Interrupteurs& inter) {
    bool fermee = false;
    NkEvent* ev = nullptr;
    while (NkEvents().PollEvent(ev)) {
        if (ev->As<NkWindowCloseEvent>() != nullptr) {
            fermee = true;
        }
        NkKeyPressEvent* touche = ev->As<NkKeyPressEvent>();
        if (touche == nullptr) {
            continue;
        }
        if (touche->GetKey() == NkKey::NK_O) {
            inter.ombres = !inter.ombres;
            Annoncer(inter);
        }
        if (touche->GetKey() == NkKey::NK_P) {
            inter.post = !inter.post;
            Annoncer(inter);
        }
        if (touche->GetKey() == NkKey::NK_A) {
            inter.occlusion = !inter.occlusion;
            Annoncer(inter);
        }
    }
    return fermee;
}

static NkPostConfig PostSelon(const NkPostConfig& complet, const Interrupteurs& inter) {
    NkPostConfig pp = complet;
    if (!inter.post) {
        pp.ssao = false;
        pp.bloom = false;
        pp.fxaa = false;
    }
    if (!inter.occlusion) {
        pp.ssao = false;
    }
    return pp;
}

int nkmain(const NkEntryState&) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    Interrupteurs inter;
    inter.ombres = EnvU64("INTER_OMBRES", 1) != 0;
    inter.post = EnvU64("INTER_POST", 1) != 0;
    inter.occlusion = EnvU64("INTER_OCCLUSION", 1) != 0;
    uint64 trameDeCapture = EnvU64("INTER_CAPTURE", 0);
    uint64 trameDeSortie = EnvU64("INTER_SORTIE", 0);
    const char* cheminCapture = std::getenv("INTER_CAPTURE_PATH");
    if (cheminCapture == nullptr || cheminCapture[0] == '\0') {
        cheminCapture = "capture.png";
    }

    NkWindowConfig cfg;
    cfg.title = "Ma salle - O : ombres, P : post-traitement, A : occlusion";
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
    NkOffscreenDesc od;
    od.width = VUE_L;
    od.height = VUE_H;
    od.hasDepth = true;
    od.hdr = false;
    od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
    od.readable = true;
    od.readback = true;
    od.name = "Salle";
    NkOffscreenTarget* cible = rEcran->CreateOffscreen(od);
    NkRendererConfig cfgSalle = NkRendererConfig::ForGame(devInit.api, VUE_L, VUE_H);
    cfgSalle.Disable(NK_SS_RENDER2D);
    cfgSalle.Disable(NK_SS_TEXT);
    cfgSalle.Disable(NK_SS_OVERLAY);
    cfgSalle.Enable(NK_SS_OFFSCREEN);
    NkRenderer* salle = NkRenderer::Create(device, cfgSalle);
    if (cible == nullptr || salle == nullptr || !salle->Initialize()) {
        return 1;
    }
    salle->SetRenderSizeOverride(VUE_L, VUE_H);
    NkTexHandle couleur = cible->GetColorResult();
    salle->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(couleur));
    const NkPostConfig postComplet = cfgSalle.postProcess;
    Interrupteurs applique;
    float32 aspect = (float32)VUE_L / (float32)VUE_H;
    Annoncer(inter);

    uint64 trame = 0;
    while (fenetre.IsOpen() && !Evenements(inter)) {
        ++trame;
        if (inter.post != applique.post || inter.occlusion != applique.occlusion) {
            salle->SetPostConfig(PostSelon(postComplet, inter));
            applique = inter;
        }
        if (!rEcran->BeginFrame()) {
            continue;
        }
        Dessiner(salle, rEcran->GetCmd(), aspect, inter.ombres);
        NkRender2D* r2d = rEcran->GetRender2D();
        if (r2d != nullptr) {
            r2d->Begin(rEcran->GetCmd(), devInit.width, devInit.height);
            float32 l = (float32)devInit.height * aspect;
            float32 x = ((float32)devInit.width - l) * 0.5f;
            r2d->DrawImage(couleur, {x, 0.f, l, (float32)devInit.height});
            r2d->End();
        }
        rEcran->Present();
        rEcran->EndFrame();
        if (trameDeCapture != 0 && trame == trameDeCapture) {
            device->WaitIdle();
            bool ok = cible->Capture(cheminCapture);
            std::printf("[interrupteurs] capture trame %llu -> %s (%s)\n",
                        (unsigned long long)trame, cheminCapture, ok ? "ok" : "echec");
        }
        if (trameDeSortie != 0 && trame >= trameDeSortie) {
            break;
        }
    }

    device->WaitIdle();
    NkRenderer::Destroy(salle);
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    return 0;
}
