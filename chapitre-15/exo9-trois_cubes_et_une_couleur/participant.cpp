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

#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>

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
const uint16 PORT_DE_JEU = 7777;
const uint64 PERIODE_D_ENVOI = 50;
const int32 POSES = 3;

struct Oeil {
    NkOffscreenTarget* cible = nullptr;
    NkRenderer* rendu = nullptr;
};

struct Tete {
    NkVec3f position = {0.f, 1.60f, 0.f};
    float32 lacet = 0.f;
    float32 tangage = 0.f;
    float32 roulis = 0.f;
};

struct Repere {
    NkVec3f avant;
    NkVec3f droite;
    NkVec3f haut;
};

struct PoseReseau {
    float32 position[3];
    float32 orientation[4];
};

struct Paquet {
    uint32 identifiant;
    uint32 trame;
    PoseReseau poses[POSES];
};

static_assert(sizeof(PoseReseau) == 28, "une pose fait 28 octets");
static_assert(sizeof(Paquet) == 92, "une personne fait 92 octets");

struct Distant {
    Paquet precedent;
    Paquet dernier;
    uint64 arrivee = 0;
    bool deux = false;
};

struct Axes {
    NkVec3f droite;
    NkVec3f haut;
    NkVec3f avant;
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

static SOCKET OuvrirSocket(uint16 port, bool diffusion) {
    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) {
        return s;
    }
    BOOL oui = TRUE;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&oui, sizeof(oui));
    if (diffusion) {
        setsockopt(s, SOL_SOCKET, SO_BROADCAST, (const char*)&oui, sizeof(oui));
    }
    u_long nonBloquant = 1;
    ioctlsocket(s, FIONBIO, &nonBloquant);
    sockaddr_in adresse = {};
    adresse.sin_family = AF_INET;
    adresse.sin_port = htons(port);
    adresse.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(s, (sockaddr*)&adresse, sizeof(adresse)) != 0) {
        closesocket(s);
        return INVALID_SOCKET;
    }
    return s;
}

static sockaddr_in Adresse(const char* ip, uint16 port) {
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    inet_pton(AF_INET, ip, &a.sin_addr);
    return a;
}

static uint32 Identifiant(const std::string& nom) {
    uint32 h = 2166136261u;
    for (char c : nom) {
        h = (h ^ (uint8)c) * 16777619u;
    }
    return h;
}

static NkVec3f Couleur(uint32 identifiant) {
    const NkVec3f palette[] = {{0.95f, 0.35f, 0.25f}, {0.25f, 0.65f, 0.95f},
                               {0.35f, 0.85f, 0.35f}, {0.95f, 0.80f, 0.20f},
                               {0.75f, 0.40f, 0.90f}, {0.20f, 0.85f, 0.80f}};
    return palette[identifiant % 6];
}

static void QuaternionDeLaTete(float32 lacet, float32 tangage, float32* q) {
    float32 sy = std::sin(Radians(lacet) * 0.5f);
    float32 cy = std::cos(Radians(lacet) * 0.5f);
    float32 sx = std::sin(Radians(tangage) * 0.5f);
    float32 cx = std::cos(Radians(tangage) * 0.5f);
    q[0] = cy * sx;
    q[1] = sy * cx;
    q[2] = -sy * sx;
    q[3] = cy * cx;
}

static NkVec3f Tourner(const float32* q, const NkVec3f& v) {
    NkVec3f u = {q[0], q[1], q[2]};
    NkVec3f t = {u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x};
    t = t * 2.f;
    NkVec3f c = {u.y * t.z - u.z * t.y, u.z * t.x - u.x * t.z, u.x * t.y - u.y * t.x};
    return v + t * q[3] + c;
}

static Axes AxesDe(const float32* q) {
    Axes a;
    a.droite = Tourner(q, {1.f, 0.f, 0.f});
    a.haut = Tourner(q, {0.f, 1.f, 0.f});
    a.avant = Tourner(q, {0.f, 0.f, -1.f});
    return a;
}

static void PoserLaPose(PoseReseau& p, const NkVec3f& position, const float32* q) {
    p.position[0] = position.x;
    p.position[1] = position.y;
    p.position[2] = position.z;
    for (int32 i = 0; i < 4; ++i) {
        p.orientation[i] = q[i];
    }
}

static Tete MaTete(bool premier, float64 t) {
    Tete tete;
    if (premier) {
        tete.position = {-0.80f, 1.60f, 0.60f + 0.05f * (float32)std::sin(t * 0.7)};
        tete.lacet = 270.f + 20.f * (float32)std::sin(t * 0.8);
        tete.tangage = -5.f;
    } else {
        tete.position = {0.80f, 1.60f, 0.60f};
        tete.lacet = 90.f + 15.f * (float32)std::sin(t * 0.6 + 1.0);
        tete.tangage = 6.f * (float32)std::sin(t);
    }
    return tete;
}

static Paquet Composer(uint32 identifiant, uint32 trame, const Tete& tete, float64 t) {
    Paquet p;
    p.identifiant = identifiant;
    p.trame = trame;
    float32 qTete[4];
    QuaternionDeLaTete(tete.lacet, tete.tangage, qTete);
    PoserLaPose(p.poses[0], tete.position, qTete);
    float32 qMains[4];
    QuaternionDeLaTete(tete.lacet, -20.f, qMains);
    Axes corps = AxesDe(qMains);
    for (int32 m = 0; m < 2; ++m) {
        float32 cote = m == 0 ? -0.22f : 0.22f;
        float32 phase = (float32)t * 2.f + (float32)m * 1.6f;
        NkVec3f local = {cote + 0.06f * std::sin(phase), -0.40f + 0.08f * std::cos(phase),
                         0.30f};
        NkVec3f main = tete.position + corps.droite * local.x + corps.haut * local.y +
                       corps.avant * local.z;
        PoserLaPose(p.poses[1 + m], main, qMains);
    }
    return p;
}

static void Envoyer(SOCKET s, const Paquet& p) {
    sockaddr_in tous = Adresse("255.255.255.255", PORT_DE_JEU);
    sendto(s, (const char*)&p, (int)sizeof(p), 0, (sockaddr*)&tous, sizeof(tous));
}

static void Recevoir(SOCKET s, uint32 moi, bool filtrer, std::map<uint32, Distant>& distants,
                     uint64 maintenant) {
    Paquet p;
    int n = recvfrom(s, (char*)&p, (int)sizeof(p), 0, nullptr, nullptr);
    while (n == (int)sizeof(p)) {
        // Version fautive : sans ce test, mon propre paquet me revient par la diffusion et je
        // dessine ma tete a l'endroit exact de mes yeux (variable PARTICIPANT_SANS_FILTRE=1).
        //
        // if (false) {
        if (filtrer && p.identifiant == moi) {
            n = recvfrom(s, (char*)&p, (int)sizeof(p), 0, nullptr, nullptr);
            continue;
        }
        Distant& d = distants[p.identifiant];
        if (d.arrivee == 0 || p.trame > d.dernier.trame) {
            d.precedent = d.arrivee == 0 ? p : d.dernier;
            d.deux = d.arrivee != 0;
            d.dernier = p;
            d.arrivee = maintenant;
        }
        n = recvfrom(s, (char*)&p, (int)sizeof(p), 0, nullptr, nullptr);
    }
}

static void Melanger(const PoseReseau& a, const PoseReseau& b, float32 f, NkVec3f& position,
                     float32* q) {
    position = {a.position[0] + (b.position[0] - a.position[0]) * f,
                a.position[1] + (b.position[1] - a.position[1]) * f,
                a.position[2] + (b.position[2] - a.position[2]) * f};
    float32 signe = 1.f;
    float32 d = 0.f;
    for (int32 i = 0; i < 4; ++i) {
        d += a.orientation[i] * b.orientation[i];
    }
    if (d < 0.f) {
        signe = -1.f;
    }
    float32 l = 0.f;
    for (int32 i = 0; i < 4; ++i) {
        q[i] = a.orientation[i] + (signe * b.orientation[i] - a.orientation[i]) * f;
        l += q[i] * q[i];
    }
    l = std::sqrt(l);
    for (int32 i = 0; i < 4; ++i) {
        q[i] /= l;
    }
}

static void PaveOriente(NkRender3D* r3d, NkMeshSystem* meshes, const NkVec3f& centre,
                        const Axes& axes, const NkVec3f& taille, const NkVec3f& teinte) {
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
    dc.roughness = 0.6f;
    r3d->Submit(dc);
}

static void SoumettreUnParticipant(NkRender3D* r3d, NkMeshSystem* meshes, const Distant& d,
                                   uint64 maintenant) {
    float32 f = 1.f;
    if (d.deux) {
        f = (float32)(maintenant - d.arrivee) / (float32)PERIODE_D_ENVOI;
        if (f > 1.f) {
            f = 1.f;
        }
    }
    NkVec3f teinte = Couleur(d.dernier.identifiant);
    for (int32 i = 0; i < POSES; ++i) {
        NkVec3f position;
        float32 q[4];
        Melanger(d.precedent.poses[i], d.dernier.poses[i], f, position, q);
        Axes axes = AxesDe(q);
        if (i == 0) {
            PaveOriente(r3d, meshes, position, axes, {0.20f, 0.13f, 0.20f}, teinte);
            PaveOriente(r3d, meshes, position + axes.avant * 0.105f + axes.haut * 0.015f, axes,
                        {0.12f, 0.03f, 0.012f}, {0.05f, 0.05f, 0.05f});
        } else {
            PaveOriente(r3d, meshes, position, axes, {0.05f, 0.05f, 0.15f}, teinte);
        }
    }
}

static void DessinerOeil(NkRenderer* r, NkICommandBuffer* cmd, const NkVec3f& oeil,
                         const Repere& repere, const std::map<uint32, Distant>& distants,
                         uint64 maintenant) {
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
    soleil.direction = {-0.3f, -1.f, -0.6f};
    soleil.color = {1.f, 0.96f, 0.88f};
    soleil.intensity = 3.f;
    soleil.castShadow = false;
    sctx.lights.PushBack(soleil);

    r3d->BeginScene(sctx);
    NkMeshSystem* meshes = r->GetMeshSystem();
    SoumettreLaSalle(r3d, meshes);
    for (const auto& paire : distants) {
        SoumettreUnParticipant(r3d, meshes, paire.second, maintenant);
    }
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

static uint64 Horloge() {
    auto t = std::chrono::system_clock::now().time_since_epoch();
    return (uint64)std::chrono::duration_cast<std::chrono::milliseconds>(t).count();
}

int nkmain(const NkEntryState&) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const char* nom = std::getenv("PARTICIPANT_NOM");
    if (nom == nullptr || nom[0] == '\0') {
        nom = "ada";
    }
    bool premier = EnvU64("PARTICIPANT_SECOND", 0) == 0;
    bool filtrer = EnvU64("PARTICIPANT_SANS_FILTRE", 0) == 0;
    uint64 instantDeCapture = EnvU64("PARTICIPANT_INSTANT", 0);
    uint64 instantDeSortie = EnvU64("PARTICIPANT_SORTIE", 0);
    const char* cheminCapture = std::getenv("PARTICIPANT_CAPTURE_PATH");
    if (cheminCapture == nullptr || cheminCapture[0] == '\0') {
        cheminCapture = "vue.png";
    }
    uint32 moi = Identifiant(nom);

    NkWindowConfig cfg;
    cfg.title = "Ma salle - trois cubes et une couleur";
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
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        return 1;
    }
    SOCKET s = OuvrirSocket(PORT_DE_JEU, true);
    if (s == INVALID_SOCKET) {
        return 1;
    }
    std::printf("[participant] %s (identifiant %08x), couleur %u, filtre de mon identifiant %s\n",
                nom, moi, moi % 6, filtrer ? "actif" : "COUPE");

    std::map<uint32, Distant> distants;
    uint64 dernierEnvoi = 0;
    bool captureFaite = false;
    while (fenetre.IsOpen() && !Fermee()) {
        uint64 maintenant = Horloge();
        float64 t = (float64)(maintenant % 1000000) / 1000.0;
        Tete tete = MaTete(premier, t);
        uint64 trame = maintenant / PERIODE_D_ENVOI;
        if (trame != dernierEnvoi) {
            Envoyer(s, Composer(moi, (uint32)trame, tete, t));
            dernierEnvoi = trame;
        }
        Recevoir(s, moi, filtrer, distants, maintenant);

        Repere repere = RepereDeLaTete(tete);
        if (rEcran->BeginFrame()) {
            NkICommandBuffer* cmd = rEcran->GetCmd();
            for (int32 e = 0; e < 2; ++e) {
                float32 cote = ECART_DES_YEUX * (e == 0 ? -0.5f : 0.5f);
                DessinerOeil(yeux[e].rendu, cmd, tete.position + repere.droite * cote, repere,
                             distants, maintenant);
            }
            Afficher(rEcran, yeux, devInit.width, devInit.height);
            rEcran->Present();
            rEcran->EndFrame();
        }
        if (instantDeCapture != 0 && !captureFaite && maintenant >= instantDeCapture) {
            device->WaitIdle();
            bool ok = yeux[0].cible->Capture(cheminCapture);
            std::printf("[participant] capture a l'horloge %llu (trame partagee %llu) -> %s (%s)\n",
                        (unsigned long long)maintenant, (unsigned long long)trame, cheminCapture,
                        ok ? "ok" : "echec");
            for (const auto& paire : distants) {
                std::printf("[participant]   participant %08x dessine, dernier paquet trame %u%s\n",
                            paire.first, paire.second.dernier.trame,
                            paire.first == moi ? " (C'EST MOI)" : "");
            }
            captureFaite = true;
        }
        if (instantDeSortie != 0 && maintenant >= instantDeSortie) {
            break;
        }
    }

    closesocket(s);
    WSACleanup();
    device->WaitIdle();
    for (int32 e = 0; e < 2; ++e) {
        NkRenderer::Destroy(yeux[e].rendu);
    }
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    return 0;
}
