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
#include <thread>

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
const uint16 PORT_DU_BANC = 7781;
const uint16 PORT_DU_DISTANT = 7782;
const uint64 PERIODE_D_ENVOI = 50;
const uint64 BORNE_D_EXTRAPOLATION = 100;
const int32 POSES = 3;
const int32 TRAINEE = 15;
const uint64 FIN_DE_LA_SACCADE = 3000;
const uint64 DEBUT_DU_RELEVE = 4000;
const uint64 INSTANT_DE_LA_COUPURE = 7000;
const uint64 INSTANT_DE_SORTIE = 7600;
const int32 IMAGES_A_RELEVER = 12;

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

struct Rendu {
    NkVec3f poses[POSES];
    float32 orientations[POSES][4];
    float32 fraction = 1.f;
    uint64 depuisLeDernier = 0;
    uint64 extrapole = 0;
};

struct Banc {
    Distant distant;
    NkVec3f trainee[TRAINEE];
    int32 tete = 0;
    int32 remplie = 0;
    bool interpoler = false;
    const char* etiquette = "SANS INTERPOLATION";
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

struct Glyphe {
    char lettre;
    const char* rangs[7];
};

const Glyphe GLYPHES[] = {
    {'A', {" ### ", "#   #", "#   #", "#####", "#   #", "#   #", "#   #"}},
    {'B', {"#### ", "#   #", "#   #", "#### ", "#   #", "#   #", "#### "}},
    {'C', {" ####", "#    ", "#    ", "#    ", "#    ", "#    ", " ####"}},
    {'D', {"#### ", "#   #", "#   #", "#   #", "#   #", "#   #", "#### "}},
    {'E', {"#####", "#    ", "#    ", "#### ", "#    ", "#    ", "#####"}},
    {'F', {"#####", "#    ", "#    ", "#### ", "#    ", "#    ", "#    "}},
    {'G', {" ####", "#    ", "#    ", "#  ##", "#   #", "#   #", " ####"}},
    {'H', {"#   #", "#   #", "#   #", "#####", "#   #", "#   #", "#   #"}},
    {'I', {" ### ", "  #  ", "  #  ", "  #  ", "  #  ", "  #  ", " ### "}},
    {'J', {"  ###", "   # ", "   # ", "   # ", "   # ", "#  # ", " ##  "}},
    {'K', {"#   #", "#  # ", "# #  ", "##   ", "# #  ", "#  # ", "#   #"}},
    {'L', {"#    ", "#    ", "#    ", "#    ", "#    ", "#    ", "#####"}},
    {'M', {"#   #", "## ##", "# # #", "# # #", "#   #", "#   #", "#   #"}},
    {'N', {"#   #", "##  #", "# # #", "#  ##", "#   #", "#   #", "#   #"}},
    {'O', {" ### ", "#   #", "#   #", "#   #", "#   #", "#   #", " ### "}},
    {'P', {"#### ", "#   #", "#   #", "#### ", "#    ", "#    ", "#    "}},
    {'Q', {" ### ", "#   #", "#   #", "#   #", "# # #", "#  # ", " ## #"}},
    {'R', {"#### ", "#   #", "#   #", "#### ", "# #  ", "#  # ", "#   #"}},
    {'S', {" ####", "#    ", "#    ", " ### ", "    #", "    #", "#### "}},
    {'T', {"#####", "  #  ", "  #  ", "  #  ", "  #  ", "  #  ", "  #  "}},
    {'U', {"#   #", "#   #", "#   #", "#   #", "#   #", "#   #", " ### "}},
    {'V', {"#   #", "#   #", "#   #", "#   #", "#   #", " # # ", "  #  "}},
    {'W', {"#   #", "#   #", "#   #", "# # #", "# # #", "## ##", "#   #"}},
    {'X', {"#   #", "#   #", " # # ", "  #  ", " # # ", "#   #", "#   #"}},
    {'Y', {"#   #", "#   #", " # # ", "  #  ", "  #  ", "  #  ", "  #  "}},
    {'Z', {"#####", "    #", "   # ", "  #  ", " #   ", "#    ", "#####"}},
    {'0', {" ### ", "#   #", "#  ##", "# # #", "##  #", "#   #", " ### "}},
    {'1', {"  #  ", " ##  ", "  #  ", "  #  ", "  #  ", "  #  ", " ### "}},
    {'2', {" ### ", "#   #", "    #", "   # ", "  #  ", " #   ", "#####"}},
    {'3', {"#### ", "    #", "    #", " ### ", "    #", "    #", "#### "}},
    {'4', {"   # ", "  ## ", " # # ", "#  # ", "#####", "   # ", "   # "}},
    {'5', {"#####", "#    ", "#### ", "    #", "    #", "#   #", " ### "}},
    {'6', {" ### ", "#    ", "#    ", "#### ", "#   #", "#   #", " ### "}},
    {'7', {"#####", "    #", "   # ", "  #  ", " #   ", " #   ", " #   "}},
    {'8', {" ### ", "#   #", "#   #", " ### ", "#   #", "#   #", " ### "}},
    {'9', {" ### ", "#   #", "#   #", " ####", "    #", "    #", " ### "}},
    {'.', {"     ", "     ", "     ", "     ", "     ", " ##  ", " ##  "}},
    {':', {"     ", "  #  ", "  #  ", "     ", "  #  ", "  #  ", "     "}},
    {'-', {"     ", "     ", "     ", "#####", "     ", "     ", "     "}},
    {'_', {"     ", "     ", "     ", "     ", "     ", "     ", "#####"}},
    {'=', {"     ", "     ", "#####", "     ", "#####", "     ", "     "}},
    {'>', {"#    ", " #   ", "  #  ", "   # ", "  #  ", " #   ", "#    "}},
};

static const Glyphe* TrouverGlyphe(char c) {
    if (c >= 'a' && c <= 'z') {
        c = (char)(c - 'a' + 'A');
    }
    for (const Glyphe& g : GLYPHES) {
        if (g.lettre == c) {
            return &g;
        }
    }
    return nullptr;
}

static void Ecrire(NkRender3D* r3d, NkMeshSystem* meshes, const char* texte,
                   const NkVec3f& coinHautGauche, float32 hauteur, const NkVec3f& teinte) {
    const float32 cellule = hauteur / 7.f;
    float32 x = coinHautGauche.x;
    for (const char* c = texte; *c != '\0'; ++c) {
        const Glyphe* g = TrouverGlyphe(*c);
        if (g != nullptr) {
            for (int32 rang = 0; rang < 7; ++rang) {
                for (int32 col = 0; col < 5; ++col) {
                    if (g->rangs[rang][col] != '#') {
                        continue;
                    }
                    NkVec3f p = {x + cellule * ((float32)col + 0.5f),
                                 coinHautGauche.y - cellule * ((float32)rang + 0.5f),
                                 coinHautGauche.z};
                    Pave(r3d, meshes, p, {cellule, cellule, 0.002f}, teinte, 0.9f);
                }
            }
        }
        x += cellule * 6.f;
    }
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

static Paquet ComposerLeDistant(uint32 trame, float64 t) {
    Paquet p;
    p.identifiant = 0x0d157a17u;
    p.trame = trame;
    float32 qTete[4];
    QuaternionDeLaTete(180.f, -8.f, qTete);
    PoserLaPose(p.poses[0], {0.f, 1.60f, -0.70f}, qTete);
    float32 qMains[4];
    QuaternionDeLaTete(180.f, -10.f, qMains);
    PoserLaPose(p.poses[1], {-0.30f, 1.55f, -0.50f}, qMains);
    NkVec3f main = {0.40f * (float32)std::sin(t * 4.0), 1.35f, -0.35f};
    PoserLaPose(p.poses[2], main, qMains);
    return p;
}

static uint64 Horloge() {
    auto t = std::chrono::system_clock::now().time_since_epoch();
    return (uint64)std::chrono::duration_cast<std::chrono::milliseconds>(t).count();
}

static void FaireLeDistant(SOCKET emetteur, uint64 depart) {
    sockaddr_in distant = Adresse("127.0.0.1", PORT_DU_DISTANT);
    uint64 dernierEnvoi = 0;
    uint64 maintenant = Horloge();
    while (maintenant - depart < INSTANT_DE_LA_COUPURE) {
        uint64 trame = maintenant / PERIODE_D_ENVOI;
        if (trame != dernierEnvoi) {
            float64 t = (float64)(maintenant - depart) / 1000.0;
            Paquet p = ComposerLeDistant((uint32)trame, t);
            sendto(emetteur, (const char*)&p, (int)sizeof(p), 0, (sockaddr*)&distant,
                   sizeof(distant));
            dernierEnvoi = trame;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        maintenant = Horloge();
    }
}

static uint64 MesurerUneConfiguration(SOCKET envoi, SOCKET reception, int32 personnes,
                                      int32 cadence, uint64& octetsParEnvoi) {
    sockaddr_in banc = Adresse("127.0.0.1", PORT_DU_BANC);
    uint64 envoyes = 0;
    uint64 paquets = 0;
    uint64 recus = 0;
    Paquet p = ComposerLeDistant(0, 0.0);
    char tampon[1500];
    uint64 debut = Horloge();
    for (int32 k = 0; k < cadence; ++k) {
        uint64 echeance = debut + (uint64)k * 1000 / (uint64)cadence;
        while (Horloge() < echeance) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        for (int32 personne = 0; personne < personnes; ++personne) {
            p.identifiant = (uint32)personne + 1;
            p.trame = (uint32)k;
            int n = sendto(envoi, (const char*)&p, (int)sizeof(p), 0, (sockaddr*)&banc,
                           sizeof(banc));
            if (n > 0) {
                envoyes += (uint64)n;
                paquets += 1;
            }
        }
        int r = recvfrom(reception, tampon, (int)sizeof(tampon), 0, nullptr, nullptr);
        while (r > 0) {
            recus += (uint64)r;
            r = recvfrom(reception, tampon, (int)sizeof(tampon), 0, nullptr, nullptr);
        }
    }
    while (Horloge() < debut + 1000) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    int r = recvfrom(reception, tampon, (int)sizeof(tampon), 0, nullptr, nullptr);
    while (r > 0) {
        recus += (uint64)r;
        r = recvfrom(reception, tampon, (int)sizeof(tampon), 0, nullptr, nullptr);
    }
    octetsParEnvoi = paquets == 0 ? 0 : envoyes / paquets;
    std::printf("[banc] %d personne(s) a %d Hz : %llu octets envoyes en %llu paquets, %llu recus "
                "en %llu ms\n",
                personnes, cadence, (unsigned long long)envoyes, (unsigned long long)paquets,
                (unsigned long long)recus, (unsigned long long)(Horloge() - debut));
    return recus;
}

static bool MesurerLeDebit(const char* chemin) {
    SOCKET envoi = OuvrirSocket(0, false);
    SOCKET reception = OuvrirSocket(PORT_DU_BANC, false);
    if (envoi == INVALID_SOCKET || reception == INVALID_SOCKET) {
        return false;
    }
    FILE* f = std::fopen(chemin, "w");
    if (f == nullptr) {
        return false;
    }
    const int32 cadences[] = {20, 72};
    const int32 effectifs[] = {1, 2, 4, 8};
    for (int32 cadence : cadences) {
        for (int32 personnes : effectifs) {
            uint64 octets = 0;
            uint64 debit = MesurerUneConfiguration(envoi, reception, personnes, cadence, octets);
            std::fprintf(f, "personnes : %d, cadence : %d, octets : %llu, debit : %llu\n",
                         personnes, cadence, (unsigned long long)octets,
                         (unsigned long long)debit);
        }
    }
    std::fclose(f);
    closesocket(envoi);
    closesocket(reception);
    return true;
}

static void Recevoir(SOCKET s, Distant& d, uint64 maintenant) {
    Paquet p;
    int n = recvfrom(s, (char*)&p, (int)sizeof(p), 0, nullptr, nullptr);
    while (n == (int)sizeof(p)) {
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

static Rendu Calculer(const Distant& d, bool interpoler, uint64 maintenant) {
    Rendu r;
    r.depuisLeDernier = maintenant - d.arrivee;
    if (interpoler && d.deux) {
        r.fraction = (float32)r.depuisLeDernier / (float32)PERIODE_D_ENVOI;
        if (r.fraction > 1.f) {
            r.fraction = 1.f;
        }
    }
    float32 extra = 0.f;
    if (interpoler && d.deux && r.depuisLeDernier > PERIODE_D_ENVOI) {
        r.extrapole = r.depuisLeDernier - PERIODE_D_ENVOI;
        if (r.extrapole > BORNE_D_EXTRAPOLATION) {
            r.extrapole = BORNE_D_EXTRAPOLATION;
        }
        extra = (float32)r.extrapole / (float32)PERIODE_D_ENVOI;
    }
    for (int32 i = 0; i < POSES; ++i) {
        const PoseReseau& a = d.precedent.poses[i];
        const PoseReseau& b = d.dernier.poses[i];
        Melanger(a, b, r.fraction, r.poses[i], r.orientations[i]);
        NkVec3f vitesse = {b.position[0] - a.position[0], b.position[1] - a.position[1],
                           b.position[2] - a.position[2]};
        r.poses[i] = r.poses[i] + vitesse * extra;
    }
    return r;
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

static void SoumettreLeBanc(NkRender3D* r3d, NkMeshSystem* meshes, const Banc& banc,
                            const Rendu& rendu) {
    const NkVec3f teinte = {0.20f, 0.45f, 0.95f};
    for (int32 i = 0; i < POSES; ++i) {
        Axes axes = AxesDe(rendu.orientations[i]);
        if (i == 0) {
            PaveOriente(r3d, meshes, rendu.poses[i], axes, {0.20f, 0.13f, 0.20f}, teinte);
            PaveOriente(r3d, meshes, rendu.poses[i] + axes.avant * 0.105f, axes,
                        {0.12f, 0.03f, 0.012f}, {0.05f, 0.05f, 0.05f});
        } else {
            PaveOriente(r3d, meshes, rendu.poses[i], axes, {0.05f, 0.05f, 0.15f}, teinte);
        }
    }
    for (int32 k = 1; k < banc.remplie; ++k) {
        int32 indice = (banc.tete - 1 - k + TRAINEE * 2) % TRAINEE;
        float32 age = 1.f - (float32)k / (float32)TRAINEE;
        NkVec3f centre = banc.trainee[indice] + NkVec3f{0.f, -0.10f - 0.022f * (float32)k, 0.f};
        NkVec3f teinteTrainee = {0.15f + 0.8f * age, 0.9f * age, 0.2f};
        Pave(r3d, meshes, centre, {0.02f, 0.02f, 0.02f}, teinteTrainee, 0.5f);
    }
    Ecrire(r3d, meshes, banc.etiquette, {-0.42f, 1.95f, -1.00f}, 0.06f, {0.1f, 0.1f, 0.1f});
}

static void DessinerOeil(NkRenderer* r, NkICommandBuffer* cmd, const NkVec3f& oeil,
                         const Repere& repere, const Banc& banc, const Rendu& rendu) {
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
    cd.fovY = 70.f;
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
    SoumettreLeBanc(r3d, meshes, banc, rendu);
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

static const char* Chemin(const char* variable, const char* parDefaut) {
    const char* c = std::getenv(variable);
    if (c == nullptr || c[0] == '\0') {
        return parDefaut;
    }
    return c;
}

static float32 PositionSurLePas(const Distant& d, const NkVec3f& main) {
    const PoseReseau& a = d.precedent.poses[2];
    const PoseReseau& b = d.dernier.poses[2];
    float32 pas = b.position[0] - a.position[0];
    if (std::fabs(pas) < 0.0001f) {
        return 0.f;
    }
    return (main.x - a.position[0]) / pas;
}

int nkmain(const NkEntryState&) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const char* cheminDebit = Chemin("BANC_DEBIT_PATH", "debit.txt");
    const char* cheminInterpolation = Chemin("BANC_INTERPOLATION_PATH", "interpolation.txt");
    const char* cheminSaccade = Chemin("BANC_SACCADE_PATH", "saccade.png");
    const char* cheminLisse = Chemin("BANC_LISSE_PATH", "");

    NkWindowConfig cfg;
    cfg.title = "Ma salle - le banc du debit et du glissement";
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
    std::printf("[banc] un paquet de pose fait %u octets (en-tete de %u octets compris)\n",
                (unsigned)sizeof(Paquet), (unsigned)(sizeof(Paquet) - sizeof(PoseReseau) * POSES));
    if (!MesurerLeDebit(cheminDebit)) {
        return 1;
    }
    SOCKET emetteur = OuvrirSocket(0, false);
    SOCKET s = OuvrirSocket(PORT_DU_DISTANT, false);
    if (emetteur == INVALID_SOCKET || s == INVALID_SOCKET) {
        return 1;
    }
    FILE* releve = std::fopen(cheminInterpolation, "w");
    if (releve == nullptr) {
        return 1;
    }

    Tete moi;
    moi.position = {0.f, 1.40f, 0.45f};
    moi.tangage = -8.f;
    Repere repere = RepereDeLaTete(moi);
    Banc banc;
    uint64 depart = Horloge();
    std::thread leDistant(FaireLeDistant, emetteur, depart);
    uint64 image = 0;
    int32 relevees = 0;
    bool saccadeFaite = false;
    bool lisseFaite = cheminLisse[0] == '\0';
    uint64 dernierExtrapole = 0;
    uint64 debutDesImages = 0;
    while (fenetre.IsOpen() && !Fermee()) {
        uint64 maintenant = Horloge();
        uint64 ecoule = maintenant - depart;
        float64 t = (float64)ecoule / 1000.0;
        Recevoir(s, banc.distant, maintenant);
        banc.interpoler = ecoule >= FIN_DE_LA_SACCADE;
        banc.etiquette = banc.interpoler ? "AVEC INTERPOLATION" : "SANS INTERPOLATION";
        if (banc.distant.arrivee == 0) {
            continue;
        }
        Rendu rendu = Calculer(banc.distant, banc.interpoler, maintenant);
        banc.trainee[banc.tete] = rendu.poses[2];
        banc.tete = (banc.tete + 1) % TRAINEE;
        if (banc.remplie < TRAINEE) {
            banc.remplie += 1;
        }
        image += 1;
        if (image == 1) {
            debutDesImages = maintenant;
        }

        if (rEcran->BeginFrame()) {
            NkICommandBuffer* cmd = rEcran->GetCmd();
            for (int32 e = 0; e < 2; ++e) {
                float32 cote = ECART_DES_YEUX * (e == 0 ? -0.5f : 0.5f);
                DessinerOeil(yeux[e].rendu, cmd, moi.position + repere.droite * cote, repere, banc,
                             rendu);
            }
            Afficher(rEcran, yeux, devInit.width, devInit.height);
            rEcran->Present();
            rEcran->EndFrame();
        }

        bool rapide = std::fabs(std::cos(t * 4.0)) > 0.9;
        bool trainee = banc.remplie == TRAINEE;
        if (!saccadeFaite && ecoule > 1500 && rapide && trainee) {
            device->WaitIdle();
            bool ok = yeux[0].cible->Capture(cheminSaccade);
            std::printf("[banc] saccade capturee a %llu ms, interpolation coupee -> %s (%s)\n",
                        (unsigned long long)ecoule, cheminSaccade, ok ? "ok" : "echec");
            saccadeFaite = true;
        }
        bool aRelever = ecoule >= DEBUT_DU_RELEVE && relevees < IMAGES_A_RELEVER;
        if (aRelever && (relevees > 0 || rapide)) {
            int32 fraction = (int32)std::lround(rendu.fraction * 1000.f);
            int32 position = (int32)std::lround(PositionSurLePas(banc.distant, rendu.poses[2])
                                                * 1000.f);
            std::fprintf(releve, "image : %llu, fraction : %d, position : %d\n",
                         (unsigned long long)image, fraction, position);
            std::printf("[banc] image %llu a %llu ms : %llu ms depuis le dernier paquet, main en "
                        "x = %.4f m\n",
                        (unsigned long long)image, (unsigned long long)ecoule,
                        (unsigned long long)rendu.depuisLeDernier, rendu.poses[2].x);
            relevees += 1;
            if (relevees == IMAGES_A_RELEVER && !lisseFaite) {
                device->WaitIdle();
                bool ok = yeux[0].cible->Capture(cheminLisse);
                std::printf("[banc] vue interpolee -> %s (%s)\n", cheminLisse, ok ? "ok" : "echec");
                lisseFaite = true;
            }
        }
        bool coupe = ecoule >= INSTANT_DE_LA_COUPURE;
        if (coupe && rendu.depuisLeDernier > PERIODE_D_ENVOI) {
            if (rendu.extrapole != dernierExtrapole || rendu.depuisLeDernier % 50 < 17) {
                std::printf("[banc] silence depuis %llu ms : extrapolation de %llu ms, main en "
                            "x = %.4f m\n",
                            (unsigned long long)rendu.depuisLeDernier,
                            (unsigned long long)rendu.extrapole, rendu.poses[2].x);
                dernierExtrapole = rendu.extrapole;
            }
        }
        if (ecoule >= INSTANT_DE_SORTIE) {
            break;
        }
    }

    std::fclose(releve);
    if (image > 1) {
        std::printf("[banc] %llu images en %llu ms, soit %.1f images par seconde\n",
                    (unsigned long long)image, (unsigned long long)(Horloge() - debutDesImages),
                    (float64)image * 1000.0 / (float64)(Horloge() - debutDesImages));
    }
    leDistant.join();
    closesocket(emetteur);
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
