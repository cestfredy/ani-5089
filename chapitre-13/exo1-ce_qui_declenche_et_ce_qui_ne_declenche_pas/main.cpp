#include <iostream>
#include <string>

struct Mouvement {
    const char* nom;
    const char* niveau;
    long long poids;
};

const Mouvement MOUVEMENTS[7] = {
    {"TOURNER_LA_TETE", "NUL", 0},
    {"MARCHER", "NUL", 0},
    {"VITESSE_CONSTANTE", "FAIBLE", 1},
    {"ACCELERER", "FORT", 3},
    {"MONTER_DESCENDRE", "FORT", 3},
    {"TOURNER_A_LA_MANETTE", "TRES_FORT", 8},
    {"DEPLACE_SANS_LE_VOULOIR", "TRES_FORT", 8},
};

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n = 0;
    if (!(std::cin >> n)) {
        n = 0;
    }
    long long total = 0;
    int tresForts = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long secondes = 0;
        if (!(std::cin >> nom >> secondes)) {
            break;
        }
        std::string niveau = "INCONNU";
        long long poids = 0;
        for (const Mouvement& m : MOUVEMENTS) {
            if (nom == m.nom) {
                niveau = m.niveau;
                poids = m.poids;
            }
        }
        long long score = secondes * poids;
        total += score;
        if (niveau == "TRES_FORT") {
            ++tresForts;
        }
        std::cout << nom << ' ' << niveau << ' ' << score << '\n';
    }
    std::cout << "TOTAL " << total << '\n';
    std::cout << "TRES FORTS " << tresForts << '\n';
    return 0;
}
