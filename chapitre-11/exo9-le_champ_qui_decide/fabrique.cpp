#include "NKPlatform/NkPlatformDetect.h"
#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKTime/NkTime.h"
#include "NKTime/NkChrono.h"
#include "NKLogger/NkLog.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#if defined(NK_RHI_VK_ENABLED)
#include "NKRHI/Vulkan/NkVulkanDevice.h"
#endif
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"

#include "NKXR/NKXR.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>

using namespace nkentseu;
using namespace nkentseu::renderer;
namespace nkxr = nkentseu::xr;

static const nkxr::NkXrBackendType BACKEND_CHOISI = nkxr::NkXrBackendType::NK_XR_BACKEND_SIMULATOR;

using ImagesNatives = void (*)(NkIDevice*, NkRenderer*, NkOffscreenTarget* const*, uint64 out[4]);

struct Fabrication {
    nkxr::NkXrSession* session = nullptr;
    NkIDevice* device = nullptr;
    ImagesNatives images = nullptr;
    bool casqueLie = false;
    uint32 oeilL = 640;
    uint32 oeilH = 720;
};

static void ImagesNeutres(NkIDevice*, NkRenderer*, NkOffscreenTarget* const*, uint64 out[4]) {
    for (int32 i = 0; i < 4; ++i) {
        out[i] = 0u;
    }
}

#if defined(NK_RHI_VK_ENABLED)
static void ImagesVulkan(NkIDevice* device, NkRenderer* rMain, NkOffscreenTarget* const* cibles,
                         uint64 out[4]) {
    NkVulkanDevice* vk = static_cast<NkVulkanDevice*>(device);
    NkTextureLibrary* textures = rMain->GetTextures();
    for (uint32 e = 0; e < 2; ++e) {
        uint64 couleur = textures->GetRHIHandle(cibles[e]->GetColorResult()).id;
        uint64 profondeur = textures->GetRHIHandle(cibles[e]->GetDepthResult()).id;
        out[e] = uint64(uintptr_t(vk->GetVkImage(couleur)));
        out[2 + e] = uint64(uintptr_t(vk->GetVkImage(profondeur)));
    }
}

static void* ChoisirCarte(void* vkInstance, void* user) {
    return static_cast<nkxr::NkXrSession*>(user)->GetVulkanPhysicalDevice(vkInstance);
}

static uint32 Decouper(char* liste, const char** out, uint32 cap) {
    uint32 n = 0;
    char* c = liste;
    while (*c != '\0' && n < cap) {
        while (*c == ' ') {
            ++c;
        }
        if (*c == '\0') {
            break;
        }
        out[n] = c;
        ++n;
        while (*c != '\0' && *c != ' ') {
            ++c;
        }
        if (*c == ' ') {
            *c = '\0';
            ++c;
        }
    }
    return n;
}

static void LierLeCasque(nkxr::NkXrSessionDesc& desc, NkDeviceInitInfo& devInfo, Fabrication& f) {
    nkxr::NkXrVulkanRequirements exigences;
    static const char* extInst[32];
    static const char* extDev[32];
    if (f.session == nullptr || !f.session->GetVulkanRequirements(exigences)) {
        return;
    }
    devInfo.api = NkGraphicsApi::NK_GFX_API_VULKAN;
    devInfo.context.vulkan.extraInstanceExt = extInst;
    devInfo.context.vulkan.extraInstanceExtCount = Decouper(exigences.instanceExtensions, extInst,
                                                            32);
    devInfo.context.vulkan.extraDeviceExt = extDev;
    devInfo.context.vulkan.extraDeviceExtCount = Decouper(exigences.deviceExtensions, extDev, 32);
    devInfo.context.vulkan.pickPhysicalDevice = &ChoisirCarte;
    devInfo.context.vulkan.pickPhysicalDeviceUser = f.session;
    f.device = NkDeviceFactory::CreateForApi(NkGraphicsApi::NK_GFX_API_VULKAN, devInfo);
    if (f.device == nullptr || !f.device->IsValid()) {
        return;
    }
    NkVulkanDevice* vk = static_cast<NkVulkanDevice*>(f.device);
    nkxr::NkXrVulkanBinding liaison;
    liaison.instance = vk->GetVkInstance();
    liaison.physicalDevice = vk->GetNativePhysicalDevice();
    liaison.device = vk->GetVkDevice();
    liaison.queueFamilyIndex = vk->GetGraphicsQueueFamilyIndex();
    f.casqueLie = f.session->BindVulkan(liaison);
    if (!f.casqueLie) {
        return;
    }
    const nkxr::NkXrSystemInfo info = f.session->GetSystemInfo();
    f.oeilL = uint32(float32(info.views[0].recommendedWidth) * desc.renderScale);
    f.oeilH = uint32(float32(info.views[0].recommendedHeight) * desc.renderScale);
    f.images = &ImagesVulkan;
    f.session->CreateHmdSwapchains(f.oeilL, f.oeilH);
}
#else
static void LierLeCasque(nkxr::NkXrSessionDesc&, NkDeviceInitInfo&, Fabrication&) {}
#endif

static void SeReplier(nkxr::NkXrSessionDesc& desc, NkDeviceInitInfo& devInfo, Fabrication& f) {
    logger.Warn("[Fabrique] OpenXR indisponible ou non lie : REPLI sur le simulateur.");
    if (f.session != nullptr) {
        nkxr::NkXrSession::Destroy(f.session);
    }
    if (f.device != nullptr) {
        NkDeviceFactory::Destroy(f.device);
    }
    devInfo.api = NkGraphicsApi::NK_GFX_API_NONE;
    devInfo.context.vulkan.extraInstanceExt = nullptr;
    devInfo.context.vulkan.extraInstanceExtCount = 0;
    devInfo.context.vulkan.extraDeviceExt = nullptr;
    devInfo.context.vulkan.extraDeviceExtCount = 0;
    devInfo.context.vulkan.pickPhysicalDevice = nullptr;
    devInfo.context.vulkan.pickPhysicalDeviceUser = nullptr;
    f.images = &ImagesNeutres;
    f.oeilL = devInfo.width / 2;
    f.oeilH = devInfo.height;
    desc.backend = nkxr::NkXrBackendType::NK_XR_BACKEND_SIMULATOR;
    f.session = nkxr::NkXrSession::Create(desc);
}

static bool Fabriquer(nkxr::NkXrSessionDesc desc, NkWindow& fenetre, Fabrication& f) {
    NkDeviceInitInfo devInfo{};
    devInfo.surface = fenetre.GetSurfaceDesc();
    devInfo.width = (uint32)fenetre.GetSize().width;
    devInfo.height = (uint32)fenetre.GetSize().height;
    f.images = &ImagesNeutres;
    f.oeilL = devInfo.width / 2;
    f.oeilH = devInfo.height;

    f.session = nkxr::NkXrSession::Create(desc);
    if (desc.backend == nkxr::NkXrBackendType::NK_XR_BACKEND_OPENXR) {
        logger.Info("[Fabrique] backend demande : OPENXR. Tout repli sera journalise.");
        LierLeCasque(desc, devInfo, f);
        if (!f.casqueLie) {
            SeReplier(desc, devInfo, f);
        }
    }
    if (f.device == nullptr) {
        f.device = NkDeviceFactory::CreateAutoDetect(devInfo);
    }
    if (f.session == nullptr || f.device == nullptr || !f.device->IsValid()) {
        logger.Error("[Fabrique] session ou peripherique KO");
        return false;
    }
    logger.Infof("[Fabrique] systeme : %s (%s), rendu %ux%u par oeil\n",
                 f.session->GetSystemInfo().systemName, f.casqueLie ? "casque lie" : "simulateur",
                 f.oeilL, f.oeilH);
    return true;
}

static void Pave(NkRender3D* r3d, NkMeshSystem* meshes, const NkVec3f& c, const NkVec3f& t,
                 const NkVec3f& teinte) {
    NkDrawCall3D dc;
    dc.mesh = meshes->GetCube();
    dc.transform = NkMat4f::Translate(c) * NkMat4f::Scale(t);
    NkVec3f moitie = t * 0.5f;
    dc.aabb = {c - moitie, c + moitie};
    dc.tint = teinte;
    dc.metallic = 0.f;
    dc.roughness = 0.7f;
    r3d->Submit(dc);
}

static void SoumettreScene(NkRender3D* r3d, NkMeshSystem* meshes) {
    NkDrawCall3D sol;
    sol.mesh = meshes->GetPlane();
    sol.transform = NkMat4f::Scale({12.f, 1.f, 12.f});
    sol.aabb = {{-12.f, 0.f, -12.f}, {12.f, 0.f, 12.f}};
    sol.tint = {0.30f, 0.30f, 0.33f};
    sol.metallic = 0.f;
    sol.roughness = 1.f;
    r3d->Submit(sol);
    Pave(r3d, meshes, {0.f, 1.f, -2.f}, {0.5f, 0.5f, 0.5f}, {1.f, 0.8f, 0.3f});
    const NkVec3f piliers[4] = {
        {-3.f, 1.25f, -4.f}, {3.f, 1.25f, -4.f}, {-1.5f, 1.25f, -6.f}, {1.5f, 1.25f, -6.f}};
    const NkVec3f teintes[4] = {
        {0.8f, 0.3f, 0.3f}, {0.3f, 0.8f, 0.3f}, {0.3f, 0.4f, 0.9f}, {0.9f, 0.8f, 0.2f}};
    for (int32 i = 0; i < 4; ++i) {
        Pave(r3d, meshes, piliers[i], {0.25f, 2.5f, 0.25f}, teintes[i]);
    }
}

static NkCamera3D CameraDeLaVue(const nkxr::NkXrView& vue) {
    NkCamera3DData cd;
    cd.position = vue.position;
    cd.target = cd.position + nkxr::NkXrForward(vue.orientation);
    cd.up = nkxr::NkXrUp(vue.orientation);
    cd.fovY = (vue.fov.angleUp - vue.fov.angleDown) * 180.f / math::NK_PI_F;
    float32 tanW = math::NkTan(vue.fov.angleRight) - math::NkTan(vue.fov.angleLeft);
    float32 tanH = math::NkTan(vue.fov.angleUp) - math::NkTan(vue.fov.angleDown);
    cd.aspect = 1.f;
    if (tanH > 1e-6f) {
        cd.aspect = tanW / tanH;
    }
    cd.nearPlane = 0.05f;
    cd.farPlane = 200.f;
    cd.useFovAsym = true;
    cd.fovLeft = vue.fov.angleLeft;
    cd.fovRight = vue.fov.angleRight;
    cd.fovUp = vue.fov.angleUp;
    cd.fovDown = vue.fov.angleDown;
    return NkCamera3D(cd);
}

static void DessinerOeil(NkRenderer* r, NkICommandBuffer* cmd, const nkxr::NkXrView& vue,
                         uint64 trame) {
    NkRender3D* r3d = r->GetRender3D();
    r->FlushGraphRebuilds();
    r3d->ResetFrame();
    NkMaterialCollection* materiaux = r->GetMaterialCollection();
    if (materiaux != nullptr) {
        materiaux->Upload();
    }
    NkSceneContext sctx;
    sctx.camera = CameraDeLaVue(vue);
    sctx.time = float32(trame) / 72.f;
    NkLightDesc soleil;
    soleil.type = NkLightType::NK_DIRECTIONAL;
    soleil.direction = {-0.4f, -1.f, -0.3f};
    soleil.color = {1.f, 0.95f, 0.85f};
    soleil.intensity = 3.f;
    soleil.castShadow = false;
    sctx.lights.PushBack(soleil);
    r3d->BeginScene(sctx);
    SoumettreScene(r3d, r->GetMeshSystem());
    NkRenderGraph* graphe = r->GetRenderGraph();
    if (graphe != nullptr) {
        graphe->Execute(cmd);
    }
}

static uint64 EnvU64(const char* nom) {
    const char* t = std::getenv(nom);
    if (t == nullptr || t[0] == '\0') {
        return 0;
    }
    return (uint64)std::strtoull(t, nullptr, 10);
}

struct Yeux {
    NkOffscreenTarget* cibles[2] = {nullptr, nullptr};
    NkRenderer* rendus[2] = {nullptr, nullptr};
    nkxr::NkXrSwapchain* chaines[2] = {nullptr, nullptr};
};

static bool CreerLesYeux(Yeux& y, NkIDevice* device, NkRenderer* rMain,
                         nkxr::NkXrSession* session, uint32 l, uint32 h) {
    for (uint32 e = 0; e < 2; ++e) {
        NkOffscreenDesc od;
        od.width = l;
        od.height = h;
        od.hasDepth = true;
        od.hdr = false;
        od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
        od.readable = true;
        od.readback = true;
        od.name = e == 0 ? "Oeil_Gauche" : "Oeil_Droit";
        y.cibles[e] = rMain->CreateOffscreen(od);
        NkRendererConfig cfgOeil = NkRendererConfig::ForGame(device->GetApi(), l, h);
        cfgOeil.Disable(NK_SS_RENDER2D);
        cfgOeil.Disable(NK_SS_TEXT);
        cfgOeil.Disable(NK_SS_OVERLAY);
        cfgOeil.Enable(NK_SS_OFFSCREEN);
        y.rendus[e] = NkRenderer::Create(device, cfgOeil);
        if (y.cibles[e] == nullptr || y.rendus[e] == nullptr) {
            return false;
        }
        y.rendus[e]->SetRenderSizeOverride(l, h);
        NkTexHandle couleur = y.cibles[e]->GetColorResult();
        y.rendus[e]->SetFinalColorTarget(rMain->GetTextures()->GetRHIHandle(couleur));
        y.rendus[e]->SetBackgroundColor({0.05f, 0.06f, 0.09f, 1.f});
        nkxr::NkXrSwapchainDesc sd;
        sd.width = l;
        sd.height = h;
        sd.imageCount = 1;
        sd.eye = nkxr::NkXrEye(e);
        y.chaines[e] = session->CreateSwapchain(sd);
    }
    return true;
}

static void Evenements(nkxr::NkXrSession* session, bool& tourne, bool& enCours) {
    nkxr::NkXrEvent xev;
    while (session->PollEvent(xev)) {
        if (xev.type != nkxr::NkXrEventType::NK_XR_EVENT_STATE_CHANGED) {
            continue;
        }
        if (xev.state == nkxr::NkXrSessionState::NK_XR_STATE_READY) {
            enCours = session->Begin();
        }
        if (xev.state == nkxr::NkXrSessionState::NK_XR_STATE_STOPPING) {
            session->End();
            enCours = false;
        }
        if (xev.state == nkxr::NkXrSessionState::NK_XR_STATE_EXITING) {
            tourne = false;
        }
    }
}

static void FinirLaTrame(nkxr::NkXrSession* session, const Yeux& y, const nkxr::NkXrView vues[2],
                         const nkxr::NkXrFrameState& etat, bool ontVues) {
    nkxr::NkXrLayerProjection couche;
    couche.space = nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE;
    for (uint32 e = 0; e < 2; ++e) {
        couche.views[e].pose.position = vues[e].position;
        couche.views[e].pose.orientation = vues[e].orientation;
        couche.views[e].fov = vues[e].fov;
        couche.views[e].swapchain = y.chaines[e];
        couche.views[e].imageIndex = y.chaines[e]->GetLastReleasedIndex();
    }
    nkxr::NkXrFrameEndInfo fin;
    fin.displayTime = etat.predictedDisplayTime;
    fin.projection = ontVues ? &couche : nullptr;
    session->EndFrame(fin);
}

int nkmain(const NkEntryState&) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    uint64 trameCapture = EnvU64("NK_XR_SHOT");
    uint64 trameSortie = EnvU64("NK_XR_EXIT");
    const char* cheminCapture = std::getenv("NK_XR_SHOT_PATH");
    if (cheminCapture == nullptr || cheminCapture[0] == '\0') {
        cheminCapture = "capture.png";
    }

    NkWindowConfig cfg;
    cfg.title = "Le champ qui decide";
    cfg.width = 1280;
    cfg.height = 720;
    cfg.centered = true;
    NkWindow fenetre(cfg);
    if (!fenetre.IsValid()) {
        return 1;
    }

    nkxr::NkXrSessionDesc desc;
    desc.backend = BACKEND_CHOISI;
    desc.window = &fenetre;
    desc.renderScale = 0.85f;
    desc.halfRate = false;
    desc.simulator.poseFixed = true;
    desc.simulator.yawDegrees = 0.f;
    desc.simulator.pitchDegrees = -8.f;
    desc.simulator.position = {0.f, 1.70f, 0.f};

    Fabrication f;
    if (!Fabriquer(desc, fenetre, f)) {
        return 2;
    }
    nkxr::NkXrSession* session = f.session;
    NkIDevice* device = f.device;
    uint32 largeur = (uint32)fenetre.GetSize().width;
    uint32 hauteur = (uint32)fenetre.GetSize().height;

    NkRendererConfig cfgMain = NkRendererConfig::For2D(device->GetApi(), largeur, hauteur);
    cfgMain.Enable(NK_SS_OFFSCREEN);
    NkRenderer* rMain = NkRenderer::Create(device, cfgMain);
    if (rMain == nullptr) {
        return 3;
    }
    Yeux y;
    if (!CreerLesYeux(y, device, rMain, session, f.oeilL, f.oeilH)) {
        return 4;
    }

    bool tourne = true;
    bool enCours = false;
    NkEventSystem& evenements = NkEvents();
    evenements.AddEventCallback<NkWindowCloseEvent>([&](NkWindowCloseEvent*) {
        tourne = false;
    });
    evenements.AddEventCallback<NkKeyPressEvent>([&](NkKeyPressEvent* ev) {
        if (ev->GetKey() == NkKey::NK_ESCAPE) {
            session->RequestExit();
        }
    });

    nkxr::NkXrSpace stage(nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE);
    uint64 trame = 0;
    while (tourne && fenetre.IsOpen()) {
        evenements.PollEvents();
        Evenements(session, tourne, enCours);
        if (!tourne || !enCours) {
            NkChrono::SleepMilliseconds(5);
            continue;
        }

        nkxr::NkXrFrameState etat;
        if (!session->WaitFrame(etat)) {
            continue;
        }
        session->BeginFrame();
        session->SyncActions();
        ++trame;

        nkxr::NkXrView vues[2];
        bool ontVues = session->LocateViews(stage, etat.predictedDisplayTime, vues);
        if (etat.shouldRender && ontVues && rMain->BeginFrame()) {
            NkICommandBuffer* cmd = rMain->GetCmd();
            for (uint32 e = 0; e < 2; ++e) {
                uint32 index = 0;
                y.chaines[e]->AcquireImage(index);
                DessinerOeil(y.rendus[e], cmd, vues[e], trame);
                y.chaines[e]->ReleaseImage();
            }
            NkRender2D* r2d = rMain->GetRender2D();
            if (r2d != nullptr) {
                float32 demi = float32(largeur) * 0.5f;
                r2d->Begin(cmd, largeur, hauteur);
                r2d->DrawImage(y.cibles[0]->GetColorResult(), {0.f, 0.f, demi, float32(hauteur)});
                r2d->DrawImage(y.cibles[1]->GetColorResult(), {demi, 0.f, demi, float32(hauteur)});
                r2d->End();
            }
            rMain->Present();
            rMain->EndFrame();
            uint64 natives[4];
            f.images(device, rMain, y.cibles, natives);
            session->SubmitEyes(vues, natives[0], natives[1], f.oeilL, f.oeilH, natives[2],
                                natives[3], 0.05f, 200.f);
        }
        FinirLaTrame(session, y, vues, etat, ontVues);

        if (trameCapture != 0 && trame == trameCapture) {
            device->WaitIdle();
            bool ok = y.cibles[0]->Capture(cheminCapture);
            logger.Infof("[Fabrique] capture trame %llu -> %s (%s)\n", (unsigned long long)trame,
                         cheminCapture, ok ? "ok" : "echec");
        }
        if (trameSortie != 0 && trame == trameSortie) {
            session->RequestExit();
        }
    }

    device->WaitIdle();
    for (uint32 e = 0; e < 2; ++e) {
        if (y.chaines[e] != nullptr) {
            session->DestroySwapchain(y.chaines[e]);
        }
        NkRenderer::Destroy(y.rendus[e]);
        rMain->DestroyOffscreen(y.cibles[e]);
    }
    nkxr::NkXrSession::Destroy(session);
    NkRenderer::Destroy(rMain);
    NkDeviceFactory::Destroy(device);
    fenetre.Close();
    return 0;
}
