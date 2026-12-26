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

#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>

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
const uint16 PORT_DE_BALISE = 47770;
const uint64 INTERVALLE_DES_BALISES = 1000;
const uint64 PEREMPTION = 3000;
const float32 HAUTEUR_DU_TEXTE = 0.030f;
const float32 INTERLIGNE = 0.048f;

struct Oeil {
    NkOffscreenTarget* cible = nullptr;
    NkRenderer* rendu = nullptr;
};

struct Tete {
    NkVec3f position = {0.f, 1.60f, -1.00f};
    float32 lacet = 0.f;
    float32 tangage = 0.f;
    float32 roulis = 0.f;
};

struct Repere {
    NkVec3f avant;
    NkVec3f droite;
    NkVec3f haut;
};

struct Hote {
    std::string nom;
    std::string ip;
    uint16 port = 0;
    uint64 derniere = 0;
    bool manuel = false;
};

struct Decouverte {
    std::string nom;
    uint16 portDeJeu = 7777;
    bool diffusion = true;
    SOCKET balises = INVALID_SOCKET;
    SOCKET jeu = INVALID_SOCKET;
    uint64 derniereBalise = 0;
    std::vector<Hote> hotes;
    std::string saisie;
    std::string etat;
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

static void Retenir(Decouverte& d, const std::string& nom, const std::string& ip, uint16 port,
                    bool manuel, uint64 maintenant) {
    if (nom == d.nom) {
        return;
    }
    for (Hote& h : d.hotes) {
        if (h.ip == ip && h.port == port) {
            h.nom = nom;
            h.derniere = maintenant;
            return;
        }
    }
    Hote h;
    h.nom = nom;
    h.ip = ip;
    h.port = port;
    h.derniere = maintenant;
    h.manuel = manuel;
    d.hotes.push_back(h);
    std::printf("[decouverte] %llu ms : %s apparait (%s:%u, %s)\n",
                (unsigned long long)maintenant, nom.c_str(), ip.c_str(), port,
                manuel ? "saisie manuelle" : "balise");
}

static void Oublier(Decouverte& d, uint64 maintenant) {
    for (size_t i = d.hotes.size(); i > 0; --i) {
        const Hote& h = d.hotes[i - 1];
        if (maintenant - h.derniere <= PEREMPTION) {
            continue;
        }
        std::printf("[decouverte] %llu ms : %s retire, muet depuis %llu ms\n",
                    (unsigned long long)maintenant, h.nom.c_str(),
                    (unsigned long long)(maintenant - h.derniere));
        d.hotes.erase(d.hotes.begin() + (long long)(i - 1));
    }
}

static void Emettre(Decouverte& d, uint64 maintenant) {
    if (maintenant - d.derniereBalise < INTERVALLE_DES_BALISES && d.derniereBalise != 0) {
        return;
    }
    d.derniereBalise = maintenant;
    if (d.diffusion) {
        char balise[64];
        std::snprintf(balise, sizeof(balise), "NKSALLE %s %u", d.nom.c_str(), d.portDeJeu);
        sockaddr_in tous = Adresse("255.255.255.255", PORT_DE_BALISE);
        sendto(d.balises, balise, (int)std::strlen(balise), 0, (sockaddr*)&tous, sizeof(tous));
    }
    char ping[64];
    std::snprintf(ping, sizeof(ping), "PING %s %u", d.nom.c_str(), d.portDeJeu);
    for (const Hote& h : d.hotes) {
        if (!h.manuel) {
            continue;
        }
        sockaddr_in a = Adresse(h.ip.c_str(), h.port);
        sendto(d.jeu, ping, (int)std::strlen(ping), 0, (sockaddr*)&a, sizeof(a));
    }
}

static void RecevoirLesBalises(Decouverte& d, uint64 maintenant) {
    char tampon[256];
    sockaddr_in de = {};
    int taille = sizeof(de);
    int n = recvfrom(d.balises, tampon, sizeof(tampon) - 1, 0, (sockaddr*)&de, &taille);
    while (n > 0) {
        tampon[n] = '\0';
        char nom[64] = {};
        unsigned port = 0;
        if (std::sscanf(tampon, "NKSALLE %63s %u", nom, &port) == 2) {
            char ip[32] = {};
            inet_ntop(AF_INET, &de.sin_addr, ip, sizeof(ip));
            Retenir(d, nom, ip, (uint16)port, false, maintenant);
        }
        taille = sizeof(de);
        n = recvfrom(d.balises, tampon, sizeof(tampon) - 1, 0, (sockaddr*)&de, &taille);
    }
}

static void RecevoirSurLePortDeJeu(Decouverte& d, uint64 maintenant) {
    char tampon[256];
    sockaddr_in de = {};
    int taille = sizeof(de);
    int n = recvfrom(d.jeu, tampon, sizeof(tampon) - 1, 0, (sockaddr*)&de, &taille);
    while (n > 0) {
        tampon[n] = '\0';
        char nom[64] = {};
        unsigned port = 0;
        char ip[32] = {};
        inet_ntop(AF_INET, &de.sin_addr, ip, sizeof(ip));
        if (std::sscanf(tampon, "PING %63s %u", nom, &port) == 2) {
            char pong[64];
            std::snprintf(pong, sizeof(pong), "PONG %s %u", d.nom.c_str(), d.portDeJeu);
            sendto(d.jeu, pong, (int)std::strlen(pong), 0, (sockaddr*)&de, sizeof(de));
        } else if (std::sscanf(tampon, "PONG %63s %u", nom, &port) == 2) {
            bool nouveau = true;
            for (const Hote& h : d.hotes) {
                if (h.ip == ip && h.port == (uint16)port) {
                    nouveau = false;
                }
            }
            Retenir(d, nom, ip, (uint16)port, true, maintenant);
            if (nouveau) {
                d.etat = std::string("REPONSE DE ") + nom;
            }
        }
        taille = sizeof(de);
        n = recvfrom(d.jeu, tampon, sizeof(tampon) - 1, 0, (sockaddr*)&de, &taille);
    }
}

static void ValiderLaSaisie(Decouverte& d) {
    size_t deuxPoints = d.saisie.find(':');
    if (deuxPoints == std::string::npos) {
        d.etat = "ADRESSE ATTENDUE : IP:PORT";
        return;
    }
    std::string ip = d.saisie.substr(0, deuxPoints);
    uint16 port = (uint16)std::atoi(d.saisie.c_str() + deuxPoints + 1);
    sockaddr_in a = Adresse(ip.c_str(), port);
    if (a.sin_addr.s_addr == 0 || port == 0) {
        d.etat = "ADRESSE INVALIDE";
        return;
    }
    char ping[64];
    std::snprintf(ping, sizeof(ping), "PING %s %u", d.nom.c_str(), d.portDeJeu);
    sendto(d.jeu, ping, (int)std::strlen(ping), 0, (sockaddr*)&a, sizeof(a));
    d.etat = "PING ENVOYE A " + d.saisie;
    std::printf("[decouverte] saisie manuelle : ping vers %s\n", d.saisie.c_str());
}

static void Taper(Decouverte& d, uint32 caractere) {
    if (caractere == '\r' || caractere == '\n') {
        ValiderLaSaisie(d);
        return;
    }
    if (caractere == 8) {
        if (!d.saisie.empty()) {
            d.saisie.pop_back();
        }
        return;
    }
    bool chiffre = caractere >= '0' && caractere <= '9';
    if ((chiffre || caractere == '.' || caractere == ':') && d.saisie.size() < 21) {
        d.saisie.push_back((char)caractere);
    }
}

static bool LireLesEvenements(Decouverte& d) {
    bool fermee = false;
    NkEvent* ev = nullptr;
    while (NkEvents().PollEvent(ev)) {
        if (ev->As<NkWindowCloseEvent>() != nullptr) {
            fermee = true;
        }
        NkTextInputEvent* texte = ev->As<NkTextInputEvent>();
        if (texte != nullptr) {
            Taper(d, texte->GetCodepoint());
        }
        NkKeyPressEvent* touche = ev->As<NkKeyPressEvent>();
        if (touche == nullptr) {
            continue;
        }
        if (touche->GetKey() == NkKey::NK_ENTER || touche->GetKey() == NkKey::NK_NUMPAD_ENTER) {
            Taper(d, '\r');
        }
        if (touche->GetKey() == NkKey::NK_BACK) {
            Taper(d, 8);
        }
    }
    return fermee;
}

static void SoumettreLePanneau(NkRender3D* r3d, NkMeshSystem* meshes, const Decouverte& d,
                               uint64 maintenant) {
    const float32 z = -DEMI + 0.06f;
    Pave(r3d, meshes, {0.f, 1.62f, z - 0.004f}, {1.25f, 0.50f, 0.01f}, {0.05f, 0.07f, 0.12f},
         0.9f);
    const NkVec3f blanc = {0.95f, 0.95f, 0.90f};
    const NkVec3f cyan = {0.35f, 0.90f, 1.00f};
    const NkVec3f jaune = {1.00f, 0.85f, 0.30f};
    float32 gauche = -0.58f;
    float32 y = 1.84f;
    char ligne[96];
    std::snprintf(ligne, sizeof(ligne), "%s  JEU %u  BALISE %u", d.nom.c_str(), d.portDeJeu,
                  PORT_DE_BALISE);
    Ecrire(r3d, meshes, ligne, {gauche, y, z + 0.004f}, HAUTEUR_DU_TEXTE, blanc);
    y -= INTERLIGNE;
    Ecrire(r3d, meshes, d.diffusion ? "HOTES VISIBLES :" : "DIFFUSION COUPEE - HOTES :",
           {gauche, y, z + 0.004f}, HAUTEUR_DU_TEXTE, blanc);
    for (const Hote& h : d.hotes) {
        y -= INTERLIGNE;
        std::snprintf(ligne, sizeof(ligne), "%s %u AGE %llu%s", h.nom.c_str(), h.port,
                      (unsigned long long)(maintenant - h.derniere), h.manuel ? " MANUEL" : "");
        Ecrire(r3d, meshes, ligne, {gauche, y, z + 0.004f}, HAUTEUR_DU_TEXTE, cyan);
    }
    y = 1.84f - INTERLIGNE * 7.f;
    std::snprintf(ligne, sizeof(ligne), "SAISIE MANUELLE : %s_", d.saisie.c_str());
    Ecrire(r3d, meshes, ligne, {gauche, y, z + 0.004f}, HAUTEUR_DU_TEXTE, jaune);
    y -= INTERLIGNE;
    Ecrire(r3d, meshes, d.etat.c_str(), {gauche, y, z + 0.004f}, HAUTEUR_DU_TEXTE, jaune);
}

static void DessinerOeil(NkRenderer* r, NkICommandBuffer* cmd, const NkVec3f& oeil,
                         const Repere& repere, const Decouverte& d, uint64 maintenant) {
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
    SoumettreLePanneau(r3d, meshes, d, maintenant);
    NkRenderGraph* graphe = r->GetRenderGraph();
    if (graphe != nullptr) {
        graphe->Execute(cmd);
    }
}

static void EcrireLaListe(const Decouverte& d, uint64 maintenant) {
    std::FILE* f = std::fopen("liste.txt", "w");
    if (f == nullptr) {
        return;
    }
    for (const Hote& h : d.hotes) {
        std::fprintf(f, "hote : %s, port : %u, age : %llu\n", h.nom.c_str(), h.port,
                     (unsigned long long)(maintenant - h.derniere));
    }
    std::fclose(f);
    std::printf("[decouverte] %llu ms : liste.txt ecrite (%zu hotes)\n",
                (unsigned long long)maintenant, d.hotes.size());
}

static uint64 EnvU64(const char* nom, uint64 parDefaut) {
    const char* t = std::getenv(nom);
    if (t == nullptr || t[0] == '\0') {
        return parDefaut;
    }
    return (uint64)std::strtoull(t, nullptr, 10);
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

static const char* EnvTexte(const char* nom, const char* parDefaut) {
    const char* t = std::getenv(nom);
    if (t == nullptr || t[0] == '\0') {
        return parDefaut;
    }
    return t;
}

int nkmain(const NkEntryState&) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    Decouverte d;
    d.nom = EnvTexte("DECOUVERTE_NOM", "machine-a");
    d.portDeJeu = (uint16)EnvU64("DECOUVERTE_PORT_JEU", 7777);
    d.diffusion = EnvU64("DECOUVERTE_SANS_DIFFUSION", 0) == 0;
    std::string saisieScriptee = EnvTexte("DECOUVERTE_SAISIE", "");
    uint64 instantDeLaListe = EnvU64("DECOUVERTE_LISTE", 0);
    uint64 instantDeCapture = EnvU64("DECOUVERTE_CAPTURE", 0);
    uint64 instantDeSortie = EnvU64("DECOUVERTE_SORTIE", 0);
    const char* cheminCapture = EnvTexte("DECOUVERTE_CAPTURE_PATH", "secours.png");

    NkWindowConfig cfg;
    cfg.title = "Ma salle - se trouver sans adresse IP";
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
    d.balises = OuvrirSocket(PORT_DE_BALISE, true);
    d.jeu = OuvrirSocket(d.portDeJeu, false);
    if (d.balises == INVALID_SOCKET || d.jeu == INVALID_SOCKET) {
        std::printf("[decouverte] impossible d'ouvrir les sockets\n");
        return 1;
    }
    std::printf("[decouverte] %s : balises sur %u, jeu sur %u, diffusion %s\n", d.nom.c_str(),
                PORT_DE_BALISE, d.portDeJeu, d.diffusion ? "active" : "coupee");

    const Tete tete;
    Repere repere = RepereDeLaTete(tete);
    auto debut = std::chrono::steady_clock::now();
    uint64 trame = 0;
    size_t tapes = 0;
    bool listeEcrite = false;
    bool captureFaite = false;
    while (fenetre.IsOpen()) {
        ++trame;
        auto ecoule = std::chrono::steady_clock::now() - debut;
        uint64 maintenant =
            (uint64)std::chrono::duration_cast<std::chrono::milliseconds>(ecoule).count();
        if (LireLesEvenements(d)) {
            break;
        }
        if (tapes <= saisieScriptee.size() && maintenant > 1500 && trame % 2 == 0) {
            Taper(d, tapes < saisieScriptee.size() ? (uint32)saisieScriptee[tapes] : '\r');
            ++tapes;
        }
        Emettre(d, maintenant);
        RecevoirLesBalises(d, maintenant);
        RecevoirSurLePortDeJeu(d, maintenant);
        Oublier(d, maintenant);
        if (instantDeLaListe != 0 && !listeEcrite && maintenant >= instantDeLaListe) {
            EcrireLaListe(d, maintenant);
            listeEcrite = true;
        }

        if (rEcran->BeginFrame()) {
            NkICommandBuffer* cmd = rEcran->GetCmd();
            for (int32 e = 0; e < 2; ++e) {
                float32 cote = ECART_DES_YEUX * (e == 0 ? -0.5f : 0.5f);
                DessinerOeil(yeux[e].rendu, cmd, tete.position + repere.droite * cote, repere, d,
                             maintenant);
            }
            Afficher(rEcran, yeux, devInit.width, devInit.height);
            rEcran->Present();
            rEcran->EndFrame();
        }
        if (instantDeCapture != 0 && !captureFaite && maintenant >= instantDeCapture) {
            device->WaitIdle();
            bool ok = yeux[0].cible->Capture(cheminCapture);
            std::printf("[decouverte] %llu ms : capture -> %s (%s)\n",
                        (unsigned long long)maintenant, cheminCapture, ok ? "ok" : "echec");
            captureFaite = true;
        }
        if (instantDeSortie != 0 && maintenant >= instantDeSortie) {
            break;
        }
    }

    closesocket(d.balises);
    closesocket(d.jeu);
    WSACleanup();
    device->WaitIdle();
    for (int32 e = 0; e < 2; ++e) {
        NkRenderer::Destroy(yeux[e].rendu);
    }
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    return 0;
}
