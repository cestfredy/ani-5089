#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    const char* niveaux[4] = {"CASQUE", "CARTE", "LOGICIEL", "AUCUN"};
    int n = 0;
    if (!(std::cin >> n)) {
        n = 0;
    }
    int casques = 0;
    int hybrides = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        int aboutit[3] = {0, 0, 0};
        int nettoie = 0;
        if (!(std::cin >> nom >> aboutit[0] >> aboutit[1] >> aboutit[2] >> nettoie)) {
            break;
        }
        int descentes = 0;
        while (descentes < 3 && aboutit[descentes] == 0) {
            ++descentes;
        }
        bool hybride = descentes > 0 && nettoie == 0;
        if (descentes == 0) {
            ++casques;
        }
        if (hybride) {
            ++hybrides;
        }
        std::cout << nom << ' ' << niveaux[descentes] << ' ' << descentes << ' '
                  << (hybride ? "HYBRIDE" : "PROPRE") << '\n';
    }
    std::cout << "CASQUES " << casques << '\n';
    std::cout << "HYBRIDES " << hybrides << '\n';
    return 0;
}
