#include <cstdlib>
#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    long long tolerance = 0;
    int n = 0;
    if (!(std::cin >> tolerance >> n)) {
        n = 0;
    }
    int mesures = 0;
    int divergents = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long sim = 0;
        long long casque = 0;
        if (!(std::cin >> nom >> sim >> casque)) {
            break;
        }
        ++mesures;
        long long ecart = std::llabs(sim - casque);
        std::string verdict = "DIVERGE";
        if (ecart == 0) {
            verdict = "IDENTIQUE";
        } else if (ecart <= tolerance) {
            verdict = "TOLERE";
        } else {
            ++divergents;
        }
        std::cout << nom << ' ' << ecart << ' ' << verdict << '\n';
    }
    std::cout << "DIVERGENTS " << divergents << '\n';
    std::cout << "PROUVE " << (mesures > 0 && divergents == 0 ? 1 : 0) << '\n';
    return 0;
}
