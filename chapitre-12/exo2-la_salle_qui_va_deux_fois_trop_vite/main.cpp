#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n = 0;
    if (!(std::cin >> n)) {
        n = 0;
    }
    int derives = 0;
    int lents = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long pas = 0;
        long long vitesse = 0;
        long long trames = 0;
        long long yeux = 0;
        if (!(std::cin >> nom >> pas >> vitesse >> trames >> yeux)) {
            break;
        }
        long long juste = vitesse * pas * trames / 1000000;
        long long fautive = vitesse * pas * trames * yeux / 1000000;
        long long remede = vitesse * (pas / 2) * trames / 1000000;
        if (fautive != juste) {
            ++derives;
        }
        if (remede < juste) {
            ++lents;
        }
        std::cout << nom << ' ' << juste << ' ' << fautive << ' ' << remede << '\n';
    }
    std::cout << "DERIVES " << derives << '\n';
    std::cout << "LENTS " << lents << '\n';
    return 0;
}
