#include "NKXR/NKXR.h"
#include "NKTime/NkChrono.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace nkentseu;
namespace nkxr = nkentseu::xr;

const int TRAMES = 10;

struct Releve {
    long long trame = 0;
    long long instant = 0;
    long long image = 0;
    long long x = 0;
    long long y = 0;
};

static nkxr::NkXrSession* Fabriquer(nkxr::NkXrSessionDesc desc) {
    nkxr::NkXrSession* s = nkxr::NkXrSession::Create(desc);
    if (s == nullptr && desc.backend == nkxr::NkXrBackendType::NK_XR_BACKEND_OPENXR) {
        std::printf("[test] OpenXR indisponible : REPLI sur le simulateur\n");
        desc.backend = nkxr::NkXrBackendType::NK_XR_BACKEND_SIMULATOR;
        s = nkxr::NkXrSession::Create(desc);
    }
    return s;
}

static void Vider(nkxr::NkXrSession* session) {
    nkxr::NkXrEvent ev;
    while (session->PollEvent(ev)) {
    }
}

static nkxr::NkXrSession* Ouvrir(bool openxr) {
    nkxr::NkXrSessionDesc desc;
    desc.backend = nkxr::NkXrBackendType::NK_XR_BACKEND_SIMULATOR;
    if (openxr) {
        desc.backend = nkxr::NkXrBackendType::NK_XR_BACKEND_OPENXR;
    }
    desc.window = nullptr;
    desc.ipdMeters = 0.063f;
    desc.simulator.poseFixed = true;
    desc.simulator.yawDegrees = 0.f;
    desc.simulator.pitchDegrees = 0.f;
    desc.simulator.position = {0.f, 1.70f, 0.f};
    desc.simulator.displayHz = 72.f;

    nkxr::NkXrSession* session = Fabriquer(desc);
    if (session == nullptr) {
        std::printf("[test] aucune session\n");
        return nullptr;
    }
    std::printf("[test] systeme : %s\n", session->GetSystemInfo().systemName);
    Vider(session);
    if (!session->Begin()) {
        std::printf("[test] Begin refuse\n");
        nkxr::NkXrSession::Destroy(session);
        return nullptr;
    }
    Vider(session);
    return session;
}

static void FinirLaTrame(nkxr::NkXrSession* session, nkxr::NkXrSwapchain* chaine,
                         const nkxr::NkXrView vues[2], const nkxr::NkXrFrameState& etat,
                         uint32 index) {
    nkxr::NkXrLayerProjection couche;
    couche.space = nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE;
    for (int e = 0; e < 2; ++e) {
        couche.views[e].pose.position = vues[e].position;
        couche.views[e].pose.orientation = vues[e].orientation;
        couche.views[e].fov = vues[e].fov;
        couche.views[e].swapchain = chaine;
        couche.views[e].imageIndex = index;
    }
    nkxr::NkXrFrameEndInfo fin;
    fin.displayTime = etat.predictedDisplayTime;
    fin.projection = &couche;
    session->EndFrame(fin);
}

static void Ecrire(std::FILE* f, const Releve& r) {
    std::fprintf(f, "trame : %lld, instant : %lld, image : %lld, x : %lld, y : %lld\n", r.trame,
                 r.instant, r.image, r.x, r.y);
}

static int Mesurer(bool openxr, const char* sortie) {
    nkxr::NkXrSession* session = Ouvrir(openxr);
    if (session == nullptr) {
        return 1;
    }
    nkxr::NkXrSwapchainDesc sd;
    sd.width = 640;
    sd.height = 720;
    sd.imageCount = 3;
    nkxr::NkXrSwapchain* chaine = session->CreateSwapchain(sd);
    nkxr::NkXrSpace stage(nkxr::NkXrSpaceType::NK_XR_SPACE_STAGE);
    std::FILE* f = std::fopen(sortie, "w");
    if (f == nullptr || chaine == nullptr) {
        return 1;
    }

    long long premier = 0;
    NkChrono horloge;
    for (int t = 0; t < TRAMES; ++t) {
        nkxr::NkXrFrameState etat;
        if (!session->WaitFrame(etat)) {
            std::printf("[test] WaitFrame refuse a la trame %d\n", t);
            break;
        }
        session->BeginFrame();
        nkxr::NkXrView vues[2];
        session->LocateViews(stage, etat.predictedDisplayTime, vues);
        uint32 index = 0;
        chaine->AcquireImage(index);
        chaine->ReleaseImage();
        FinirLaTrame(session, chaine, vues, etat, index);

        if (t == 0) {
            premier = (long long)etat.predictedDisplayTime;
        }
        Releve r;
        r.trame = t;
        r.instant = ((long long)etat.predictedDisplayTime - premier) / 1000;
        r.image = index;
        r.x = (long long)(vues[0].position.x * 1000.f);
        r.y = (long long)(vues[0].position.y * 1000.f);
        Ecrire(f, r);

        float64 cible = float64(t + 1) * float64(etat.predictedDisplayPeriod) * 1e-9;
        while (horloge.Elapsed().seconds < cible) {
        }
    }
    std::fclose(f);
    session->DestroySwapchain(chaine);
    session->RequestExit();
    Vider(session);
    session->End();
    nkxr::NkXrSession::Destroy(session);
    std::printf("[test] %d trames ecrites dans %s\n", TRAMES, sortie);
    return 0;
}

static int Lire(const char* chemin, Releve out[TRAMES]) {
    std::FILE* f = std::fopen(chemin, "r");
    if (f == nullptr) {
        return 0;
    }
    int n = 0;
    while (n < TRAMES) {
        Releve& r = out[n];
        int lus = std::fscanf(f, " trame : %lld, instant : %lld, image : %lld, x : %lld, y : %lld",
                              &r.trame, &r.instant, &r.image, &r.x, &r.y);
        if (lus != 5) {
            break;
        }
        ++n;
    }
    std::fclose(f);
    return n;
}

static int Comparer(const char* a, const char* b, const char* sortie) {
    Releve ra[TRAMES];
    Releve rb[TRAMES];
    int na = Lire(a, ra);
    int nb = Lire(b, rb);
    if (na != TRAMES || nb != TRAMES) {
        std::printf("[test] il faut dix trames dans chaque releve (%d et %d)\n", na, nb);
        return 1;
    }
    std::FILE* f = std::fopen(sortie, "w");
    if (f == nullptr) {
        return 1;
    }
    int differentes = 0;
    for (int t = 0; t < TRAMES; ++t) {
        long long di = std::llabs(ra[t].instant - rb[t].instant);
        long long dm = std::llabs(ra[t].image - rb[t].image);
        long long dx = std::llabs(ra[t].x - rb[t].x);
        long long dy = std::llabs(ra[t].y - rb[t].y);
        if (di != 0 || dm != 0 || dx != 0 || dy != 0) {
            ++differentes;
        }
        std::fprintf(f,
                     "trame : %lld, ecart instant : %lld, ecart image : %lld, ecart x : %lld, "
                     "ecart y : %lld\n",
                     ra[t].trame, di, dm, dx, dy);
    }
    std::fclose(f);
    std::printf("[test] %d trame(s) sur %d avec un ecart\n", differentes, TRAMES);
    return 0;
}

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc >= 3 && std::strcmp(argv[1], "sim") == 0) {
        return Mesurer(false, argv[2]);
    }
    if (argc >= 3 && std::strcmp(argv[1], "openxr") == 0) {
        return Mesurer(true, argv[2]);
    }
    if (argc >= 5 && std::strcmp(argv[1], "compare") == 0) {
        return Comparer(argv[2], argv[3], argv[4]);
    }
    std::printf("usage : test sim|openxr <releve.txt>  ou  "
                "test compare <a.txt> <b.txt> <comparaison.txt>\n");
    return 2;
}
