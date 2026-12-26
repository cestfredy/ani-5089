# c1-demo4 : Le retard réglable

## Réponse

Dans le programme, un disque suit la souris avec un retard de 0 à 200 ms. Le curseur Windows est caché : la personne ne voit que le disque. Les paliers vont de 20 en 20 ms, et le programme les mélange au hasard à chaque lancement, zéro compris. La valeur du palier n'est pas affichée à la personne. Moi, je peux la voir avec la touche Espace, et je l'ai gardée masquée pendant les essais. Après chaque palier, la personne répond, et je note avec O (« je sens quelque chose ») ou N (« rien »).

Pour les trois essais, j'ai lancé les paliers de 0 à 100 ms (`retard.exe <nom> 100`) : six paliers par personne, dans un ordre différent pour chacune. Le zéro sert de contrôle, puisqu'il n'y a aucun retard ajouté.

| Personne | Ordre des paliers et réponses | Seuil |
|---|---|---|
| Joseph | 40 O ; 0 N ; 100 O ; 20 N ; 60 O ; 80 O | 40 ms |
| Siméon | 20 O ; 60 O ; 0 N ; 80 O ; 40 N ; 100 O | 20 ms, mais pas sûr |
| Kevin | 0 N ; 80 O ; 20 N ; 100 O ; 40 O ; 60 O | 40 ms |

Personne n'a répondu O au zéro : aucune réponse n'est donnée « au hasard » sur le contrôle. Joseph et Kevin sont nets : rien à 20 ms, quelque chose dès 40 ms, et tout le reste au-dessus. Siméon est le cas intéressant : il sent 20 ms, puis ne sent rien à 40 ms un peu plus tard. Son seuil est donc autour de 20 à 40 ms, et cette incohérence montre l'intérêt du mélange. Si j'avais monté les paliers dans l'ordre, il aurait dit O à 20 ms et à tous les suivants, par attente, et j'aurais noté un seuil propre qui n'existe pas. Avec six paliers et un seul passage, on ne peut pas faire mieux que cet encadrement. Il faudrait répéter chaque palier plusieurs fois pour avoir un vrai seuil.

Il n'y a pas eu de mots à rapporter pour ces essais : j'ai noté seulement les réponses O et N.

**Comparaison au budget.** Les seuils mesurés, de 20 à 40 ms, sont au-dessus de la durée d'une image (11,1 ms à 90 Hz, 13,9 ms à 72 Hz). Ils sont au niveau des 20 ms du budget mouvement-vers-photon, ou au-dessus. Ce retard s'ajoute en plus à celui que l'ordinateur a déjà (souris, rendu, écran), donc le retard total ressenti est encore plus grand que le palier.

**Pour un casque.** Ici, la personne compare le disque à sa main, avec les yeux seulement, et elle doit chercher le retard. Dans un casque, le retard ne se voit pas comme un objet en retard : c'est le monde entier qui glisse quand la tête tourne, et c'est l'oreille interne qui le compare à ce qu'elle a mesuré. Ce conflit se sent avant même d'être vu, et il rend malade. Un retard qu'on remarque à peine sur l'écran est donc déjà de trop dans le casque : le code doit tenir sa part du budget à chaque image, et la prédiction doit rattraper le reste.

## Code

Fichier : [`main.cpp`](main.cpp)

```cpp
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
```
