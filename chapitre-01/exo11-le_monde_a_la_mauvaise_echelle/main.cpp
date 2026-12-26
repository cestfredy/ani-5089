#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

struct Objet {
    std::string nom;
    double largeur;
    double profondeur;
    double hauteur;
};

int main() {
    double facteur = 0.0;
    std::cin >> facteur;
    if (!std::cin || facteur <= 0.0) {
        return 1;
    }
    std::vector<Objet> salle = {
        {"salle", 5.00, 4.00, 2.70},
        {"porte", 0.90, 0.05, 2.00},
        {"fenetre", 1.20, 0.05, 1.20},
        {"table", 1.60, 0.80, 0.80},
        {"ordinateur", 0.40, 0.30, 0.25},
    };
    std::printf("facteur : %.2f\n", facteur);
    for (const Objet& o : salle) {
        std::printf("%-10s largeur %.2f m, profondeur %.2f m, hauteur %.2f m\n", o.nom.c_str(),
                    o.largeur * facteur, o.profondeur * facteur, o.hauteur * facteur);
    }
    return 0;
}
