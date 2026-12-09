#include <iostream>
#include <string>

static long long Pixels(long long largeur, long long hauteur, long long echelle) {
    long long l = largeur * echelle / 1000;
    long long h = hauteur * echelle / 1000;
    return l * h;
}

static long long Temps(long long fixe, long long pente, long long pixels) {
    return fixe + pente * pixels / 1000000;
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    long long fixe = 0;
    long long pente = 0;
    long long budget = 0;
    int n = 0;
    if (!(std::cin >> fixe >> pente >> budget >> n)) {
        n = 0;
    }
    int tiennent = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long largeur = 0;
        long long hauteur = 0;
        long long echelle = 0;
        if (!(std::cin >> nom >> largeur >> hauteur >> echelle)) {
            break;
        }
        long long pixels = Pixels(largeur, hauteur, echelle);
        long long temps = Temps(fixe, pente, pixels);
        bool tient = temps <= budget;
        if (tient) {
            ++tiennent;
        }
        long long meilleure = -1;
        for (long long e = 200; e <= 2000; e += 5) {
            if (Temps(fixe, pente, Pixels(largeur, hauteur, e)) <= budget) {
                meilleure = e;
            }
        }
        std::cout << nom << ' ' << pixels << ' ' << temps << ' ' << (tient ? "TIENT" : "DEPASSE")
                  << ' ';
        if (meilleure < 0) {
            std::cout << "AUCUNE\n";
        } else {
            std::cout << meilleure << '\n';
        }
    }
    std::cout << "TIENNENT " << tiennent << '\n';
    return 0;
}
