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
#include "NKAudio/NkAudio.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

using namespace nkentseu;
using namespace nkentseu::renderer;
using namespace nkentseu::audio;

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
const int32 FREQUENCE = 48000;
const int32 TAMPON_DU_MOTEUR = 480000;
const int32 BLOC = 4096;
const float32 AIGU = 6000.f;
const float32 DISTANCE_MINIMALE = 1.0f;
const NkVec3f SOURCE = {0.75f, 1.60f, 1.40f};
const float32 BORD_DU_MUR = 1.20f;
const NkVec3f MUR_MIN = {-0.15f, 0.f, -DEMI};
const NkVec3f MUR_MAX = {-0.05f, PLAFOND, BORD_DU_MUR};
const int32 LACETS = 8;
const int32 POSITIONS = 6;
const float32 Z_DES_POSITIONS[POSITIONS] = {1.40f, 1.30f, 1.10f, 0.95f, 0.70f, 0.50f};
const float32 LACET_FACE_A_LA_SOURCE = 270.f;

struct Oeil {
    NkOffscreenTarget* cible = nullptr;
    NkRenderer* rendu = nullptr;
};

struct Tete {
    NkVec3f position = {-1.00f, 1.60f, 1.65f};
    float32 lacet = 0.f;
    float32 tangage = 0.f;
    float32 roulis = 0.f;
};

struct Repere {
    NkVec3f avant;
    NkVec3f droite;
    NkVec3f haut;
};

struct Locomotion {
    NkVec3f decalage = {0.25f, 0.f, -0.25f};
};

struct Gains {
    float32 gauche = 0.f;
    float32 droite = 0.f;
};

struct Voix {
    AudioHandle continu;
    AudioHandle aigu;
};

struct Rayons {
    NkVec3f cibles[3];
    bool bloque[3];
    int32 bloques = 0;
};

float64 gPhase = 0.0;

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

static NkVec3f Auditeur(const Tete& tete, const Locomotion& loco) {
    return tete.position + loco.decalage;
}

static void PoserLAuditeur(AudioEngine& moteur, const Tete& tete, const Locomotion& loco,
                           bool orientation) {
    NkVec3f p = Auditeur(tete, loco);
    moteur.SetListenerPosition(p.x, p.y, p.z);
    if (!orientation) {
        return;
    }
    Repere r = RepereDeLaTete(tete);
    moteur.SetListenerOrientation(r.avant.x, r.avant.y, r.avant.z, r.haut.x, r.haut.y, r.haut.z);
}

static bool SegmentBloque(const NkVec3f& a, const NkVec3f& b) {
    float32 entree = 0.f;
    float32 sortie = 1.f;
    const float32 depart[3] = {a.x, a.y, a.z};
    const float32 arrivee[3] = {b.x, b.y, b.z};
    const float32 bas[3] = {MUR_MIN.x, MUR_MIN.y, MUR_MIN.z};
    const float32 haut[3] = {MUR_MAX.x, MUR_MAX.y, MUR_MAX.z};
    for (int32 i = 0; i < 3; ++i) {
        float32 d = arrivee[i] - depart[i];
        if (std::fabs(d) < 1e-6f) {
            if (depart[i] < bas[i] || depart[i] > haut[i]) {
                return false;
            }
            continue;
        }
        float32 t1 = (bas[i] - depart[i]) / d;
        float32 t2 = (haut[i] - depart[i]) / d;
        if (t1 > t2) {
            float32 t = t1;
            t1 = t2;
            t2 = t;
        }
        if (t1 > entree) {
            entree = t1;
        }
        if (t2 < sortie) {
            sortie = t2;
        }
        if (entree > sortie) {
            return false;
        }
    }
    return true;
}

static Rayons LancerTroisRayons(const NkVec3f& oreille) {
    Rayons r;
    r.cibles[0] = SOURCE;
    r.cibles[1] = SOURCE + NkVec3f(0.f, 0.30f, -0.20f);
    r.cibles[2] = SOURCE + NkVec3f(0.f, 0.f, 0.30f);
    for (int32 i = 0; i < 3; ++i) {
        r.bloque[i] = SegmentBloque(oreille, r.cibles[i]);
        if (r.bloque[i]) {
            r.bloques += 1;
        }
    }
    return r;
}

static Gains MesurerContinu(AudioEngine& moteur, const Voix& v, float32* tampon) {
    moteur.SetVolume(v.continu, 1.f);
    moteur.SetVolume(v.aigu, 0.f);
    for (int32 i = 0; i < BLOC * 2; ++i) {
        tampon[i] = 0.f;
    }
    moteur.RenderToBuffer(tampon, BLOC, 2);
    Gains g;
    for (int32 f = BLOC / 2; f < BLOC; ++f) {
        g.gauche += tampon[f * 2];
        g.droite += tampon[f * 2 + 1];
    }
    g.gauche /= (float32)(BLOC / 2);
    g.droite /= (float32)(BLOC / 2);
    return g;
}

static Gains MesurerAigu(AudioEngine& moteur, const Voix& v, float32* tampon) {
    moteur.SetVolume(v.continu, 0.f);
    moteur.SetVolume(v.aigu, 1.f);
    for (int32 i = 0; i < BLOC * 2; ++i) {
        tampon[i] = 0.f;
    }
    moteur.RenderToBuffer(tampon, BLOC, 2);
    Gains g;
    for (int32 f = BLOC / 2; f < BLOC; ++f) {
        g.gauche += tampon[f * 2] * tampon[f * 2];
        g.droite += tampon[f * 2 + 1] * tampon[f * 2 + 1];
    }
    g.gauche = std::sqrt(2.f * g.gauche / (float32)(BLOC / 2));
    g.droite = std::sqrt(2.f * g.droite / (float32)(BLOC / 2));
    return g;
}

static VoiceParams ParametresDeLaSource() {
    VoiceParams vp;
    vp.volume = 1.f;
    vp.source3d.positional = true;
    vp.source3d.useDoppler = false;
    vp.source3d.minDistance = DISTANCE_MINIMALE;
    vp.source3d.maxDistance = 50.f;
    vp.source3d.attenuationModel = AttenuationModel::INVERSE;
    vp.source3d.position[0] = SOURCE.x;
    vp.source3d.position[1] = SOURCE.y;
    vp.source3d.position[2] = SOURCE.z;
    return vp;
}

static bool DemarrerLeSon(AudioEngine& moteur, Voix& v) {
    AudioEngineConfig cfg;
    cfg.backend = AudioBackendType::NULL_OUTPUT;
    cfg.sampleRate = FREQUENCE;
    cfg.channels = 2;
    cfg.bufferSize = TAMPON_DU_MOTEUR;
    cfg.enableDoppler = false;
    cfg.enableMasterLimiter = false;
    if (!moteur.Initialize(cfg)) {
        return false;
    }
    v.continu = moteur.PlayProcedural(
        [](float32* b, int32 trames, int32 canaux) {
            for (int32 i = 0; i < trames * canaux; ++i) {
                b[i] = 1.f;
            }
        },
        ParametresDeLaSource());
    v.aigu = moteur.PlayProcedural(
        [](float32* b, int32 trames, int32 canaux) {
            const float64 pas = 2.0 * 3.14159265358979 * AIGU / FREQUENCE;
            for (int32 f = 0; f < trames; ++f) {
                float32 s = (float32)std::sin(gPhase);
                gPhase += pas;
                for (int32 c = 0; c < canaux; ++c) {
                    b[f * canaux + c] = s;
                }
            }
        },
        ParametresDeLaSource());
    return v.continu.IsValid() && v.aigu.IsValid();
}

static int32 Milliemes(float32 v) {
    return (int32)std::lround(v * 1000.f);
}

static void SoumettreLaScene(NkRender3D* r3d, NkMeshSystem* meshes, const NkVec3f& oreille,
                             const Repere& regard, const Rayons& rayons) {
    SoumettreLaSalle(r3d, meshes);
    NkVec3f centreDuMur = (MUR_MIN + MUR_MAX) * 0.5f;
    Pave(r3d, meshes, centreDuMur, MUR_MAX - MUR_MIN, {0.45f, 0.50f, 0.62f}, 0.9f);
    Pave(r3d, meshes, SOURCE, {0.12f, 0.12f, 0.12f}, {1.00f, 0.55f, 0.10f}, 0.4f);
    Pave(r3d, meshes, oreille, {0.18f, 0.22f, 0.20f}, {0.80f, 0.60f, 0.48f}, 0.8f);
    Pave(r3d, meshes, oreille + regard.avant * 0.13f, {0.05f, 0.05f, 0.05f}, {0.30f, 0.20f, 0.15f},
         0.8f);
    for (int32 i = 0; i < 3; ++i) {
        NkVec3f teinte = {0.20f, 0.85f, 0.30f};
        if (rayons.bloque[i]) {
            teinte = {0.95f, 0.20f, 0.15f};
        }
        NkVec3f d = rayons.cibles[i] - oreille;
        for (int32 k = 1; k < 60; ++k) {
            NkVec3f p = oreille + d * ((float32)k / 60.f);
            Pave(r3d, meshes, p, {0.015f, 0.015f, 0.015f}, teinte, 0.5f);
        }
    }
}

static void DessinerOeil(NkRenderer* r, NkICommandBuffer* cmd, const NkVec3f& oeil,
                         const NkVec3f& cible, const NkVec3f& oreille, const Repere& regard,
                         const Rayons& rayons) {
    NkRender3D* r3d = r->GetRender3D();
    r->FlushGraphRebuilds();
    r3d->ResetFrame();
    NkMaterialCollection* materiaux = r->GetMaterialCollection();
    if (materiaux != nullptr) {
        materiaux->Upload();
    }
    NkCamera3DData cd;
    cd.position = oeil;
    cd.target = cible;
    cd.up = {0.f, 1.f, 0.f};
    cd.fovY = 80.f;
    cd.aspect = (float32)OEIL_L / (float32)OEIL_H;
    cd.nearPlane = 0.05f;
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
    SoumettreLaScene(r3d, r->GetMeshSystem(), oreille, regard, rayons);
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

int nkmain(const NkEntryState&) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    uint64 trameDeCapture = EnvU64("AUDITEUR_CAPTURE", 0);
    uint64 trameDeSortie = EnvU64("AUDITEUR_SORTIE", 0);

    NkWindowConfig cfg;
    cfg.title = "Ma salle - une source fixe, une tete qui tourne";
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

    AudioEngine& moteur = AudioEngine::Instance();
    Voix voix;
    if (!DemarrerLeSon(moteur, voix)) {
        std::printf("[son] le moteur audio n'a pas demarre\n");
        return 1;
    }
    static float32 tampon[BLOC * 2];
    std::FILE* panoramique = std::fopen("panoramique.txt", "w");
    std::FILE* occlusion = std::fopen("occlusion.txt", "w");
    if (panoramique == nullptr || occlusion == nullptr) {
        return 1;
    }

    Tete tete;
    Locomotion loco;
    uint64 trame = 0;
    while (fenetre.IsOpen() && !Fermee()) {
        ++trame;
        int32 etape = (int32)trame - 1;
        bool oubli = etape < LACETS;
        bool tour = etape >= LACETS && etape < 2 * LACETS;
        bool mur = etape >= 2 * LACETS && etape < 2 * LACETS + POSITIONS;
        int32 position = 0;
        if (oubli || tour) {
            tete.lacet = (float32)((etape % LACETS) * 45);
            loco.decalage.z = Z_DES_POSITIONS[0] - tete.position.z;
        } else {
            position = etape - 2 * LACETS;
            if (position >= POSITIONS) {
                position = 3;
            }
            tete.lacet = LACET_FACE_A_LA_SOURCE;
            loco.decalage.z = Z_DES_POSITIONS[position] - tete.position.z;
        }
        NkVec3f oreille = Auditeur(tete, loco);
        Rayons rayons = LancerTroisRayons(oreille);
        int32 occ = rayons.bloques * 1000 / 3;
        moteur.SetSourceOcclusion(voix.continu, (float32)occ / 1000.f);
        moteur.SetSourceOcclusion(voix.aigu, (float32)occ / 1000.f);
        PoserLAuditeur(moteur, tete, loco, !oubli);
        Gains continu = MesurerContinu(moteur, voix, tampon);
        Gains aigu = MesurerAigu(moteur, voix, tampon);

        if (oubli) {
            std::printf("[son] orientation oubliee, lacet %3.0f : gauche %d, droite %d\n",
                        tete.lacet, Milliemes(continu.gauche), Milliemes(continu.droite));
        }
        if (tour) {
            std::fprintf(panoramique, "lacet : %d, gauche : %d, droite : %d\n", (int32)tete.lacet,
                         Milliemes(continu.gauche), Milliemes(continu.droite));
            std::printf("[son] lacet %3.0f : gauche %d, droite %d (auditeur %.2f %.2f %.2f)\n",
                        tete.lacet, Milliemes(continu.gauche), Milliemes(continu.droite),
                        oreille.x, oreille.y, oreille.z);
        }
        if (mur) {
            std::fprintf(occlusion, "position : %d, bloques : %d, occlusion : %d, volume : %d\n",
                         position, rayons.bloques, occ, 1000 - occ);
            std::printf("[son] position %d (auditeur z %.2f) : rayons %d%d%d, occlusion %d ; "
                        "moteur : continu %d, aigu 6 kHz %d (par oreille, la plus forte)\n",
                        position, oreille.z, rayons.bloque[0], rayons.bloque[1],
                        rayons.bloque[2], occ, Milliemes(std::fmax(continu.gauche, continu.droite)),
                        Milliemes(std::fmax(aigu.gauche, aigu.droite)));
        }
        if (etape == 2 * LACETS + POSITIONS) {
            std::fclose(panoramique);
            std::fclose(occlusion);
            panoramique = nullptr;
            occlusion = nullptr;
            std::printf("[son] panoramique.txt et occlusion.txt ecrits\n");
        }

        Repere regard = RepereDeLaTete(tete);
        NkVec3f observateur = {-0.95f, 2.35f, 1.95f};
        NkVec3f vise = {0.f, 1.35f, 0.90f};
        if (rEcran->BeginFrame()) {
            NkICommandBuffer* cmd = rEcran->GetCmd();
            for (int32 e = 0; e < 2; ++e) {
                NkVec3f cote = {ECART_DES_YEUX * (e == 0 ? -0.5f : 0.5f), 0.f, 0.f};
                DessinerOeil(yeux[e].rendu, cmd, observateur + cote, vise + cote, oreille, regard,
                             rayons);
            }
            Afficher(rEcran, yeux, devInit.width, devInit.height);
            rEcran->Present();
            rEcran->EndFrame();
        }
        if (trameDeCapture != 0 && trame == trameDeCapture) {
            device->WaitIdle();
            bool ok = yeux[0].cible->Capture("avant.png");
            std::printf("[son] capture trame %llu, position %d -> avant.png (%s)\n",
                        (unsigned long long)trame, position, ok ? "ok" : "echec");
        }
        if (trameDeSortie != 0 && trame >= trameDeSortie) {
            break;
        }
    }

    if (panoramique != nullptr) {
        std::fclose(panoramique);
    }
    if (occlusion != nullptr) {
        std::fclose(occlusion);
    }
    moteur.Shutdown();
    device->WaitIdle();
    for (int32 e = 0; e < 2; ++e) {
        NkRenderer::Destroy(yeux[e].rendu);
    }
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    return 0;
}
