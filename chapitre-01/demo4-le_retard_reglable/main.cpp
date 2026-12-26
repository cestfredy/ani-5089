#include "raylib.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <random>
#include <vector>

struct Echantillon {
    double t;
    Vector2 p;
};

std::vector<int> Paliers(int maximum) {
    std::vector<int> paliers;
    for (int ms = 0; ms <= maximum; ms += 20) {
        paliers.push_back(ms);
    }
    std::random_device graine;
    std::mt19937 hasard(graine());
    std::shuffle(paliers.begin(), paliers.end(), hasard);
    return paliers;
}

int main(int argc, char** argv) {
    const char* personne = argc > 1 ? argv[1] : "personne";
    int maximum = argc > 2 ? std::atoi(argv[2]) : 200;
    maximum = std::clamp(maximum, 0, 200);
    FILE* journal = std::fopen("essais.txt", "a");
    if (journal == nullptr) {
        return 1;
    }
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(1280, 720, "c1-demo4");
    SetTargetFPS(0);
    HideCursor();

    std::deque<Echantillon> historique;
    std::vector<int> paliers = Paliers(maximum);
    size_t essai = 0;
    bool montrer = false;
    bool repondu = false;

    while (!WindowShouldClose() && essai < paliers.size()) {
        double t = GetTime();
        historique.push_back({t, GetMousePosition()});
        while (historique.size() > 2 && historique[1].t < t - 0.25) {
            historique.pop_front();
        }
        int retardMs = paliers[essai];

        if (IsKeyPressed(KEY_SPACE)) {
            montrer = !montrer;
        }
        bool oui = IsKeyPressed(KEY_O);
        bool non = IsKeyPressed(KEY_N);
        if ((oui || non) && !repondu) {
            std::fprintf(journal, "%s : %d ms %s\n", personne, retardMs, oui ? "O" : "N");
            std::fflush(journal);
            repondu = true;
        }
        if (IsKeyPressed(KEY_ENTER) && repondu) {
            essai += 1;
            repondu = false;
            continue;
        }

        double cible = t - retardMs / 1000.0;
        Vector2 p = historique.front().p;
        for (const auto& e : historique) {
            if (e.t > cible) {
                break;
            }
            p = e.p;
        }

        BeginDrawing();
        ClearBackground(Color{18, 18, 24, 255});
        DrawCircleV(p, 18, ORANGE);
        DrawText(TextFormat("Essai %zu / %zu", essai + 1, paliers.size()), 20, 20, 28, GRAY);
        if (montrer) {
            DrawText(TextFormat("Retard : %d ms", retardMs), 20, 56, 28, RAYWHITE);
        }
        if (repondu) {
            DrawText("Reponse notee, Entree pour l'essai suivant", 20, 92, 24, GREEN);
        }
        DrawText("O : je sens quelque chose   N : rien   Espace : montrer le retard",
                 20, GetScreenHeight() - 36, 20, GRAY);
        EndDrawing();
    }
    CloseWindow();
    std::fclose(journal);
    return 0;
}
