#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    long long echelle = 1000;
    long long budget = 0;
    int n = 0;
    if (!(std::cin >> echelle >> budget >> n)) {
        n = 0;
    }
    int tiennent = 0;
    long long economises = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long largeur = 0;
        long long hauteur = 0;
        if (!(std::cin >> nom >> largeur >> hauteur)) {
            break;
        }
        long long l = largeur * echelle / 1000;
        long long h = hauteur * echelle / 1000;
        long long total = l * h * 2;
        economises += largeur * hauteur * 2 - total;
        bool tient = total <= budget;
        if (tient) {
            ++tiennent;
        }
        std::cout << nom << ' ' << l << ' ' << h << ' ' << total << ' '
                  << (tient ? "TIENT" : "DEPASSE") << '\n';
    }
    std::cout << "TIENNENT " << tiennent << '\n';
    std::cout << "ECONOMISES " << economises << '\n';
    return 0;
}
