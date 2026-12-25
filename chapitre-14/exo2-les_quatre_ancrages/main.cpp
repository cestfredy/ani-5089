#include <iostream>
#include <string>

static std::string Recommande(const std::string& nature) {
    if (nature == "LIEU") {
        return "MONDE";
    }
    if (nature == "EMPORTE") {
        return "CORPS";
    }
    if (nature == "CONSULTE") {
        return "MAIN";
    }
    if (nature == "ALERTE_BREVE") {
        return "TETE";
    }
    return "INCONNU";
}

static std::string Verdict(const std::string& recommande, const std::string& ancrage) {
    if (recommande == "INCONNU") {
        return "INCONNU";
    }
    if (ancrage == recommande) {
        return "OK";
    }
    if (ancrage == "TETE") {
        return "SE DEROBE";
    }
    return "MAUVAIS ANCRAGE";
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n = 0;
    if (!(std::cin >> n)) {
        n = 0;
    }
    int derobent = 0;
    int bienPlacees = 0;
    for (int i = 0; i < n; ++i) {
        std::string info;
        std::string nature;
        std::string ancrage;
        if (!(std::cin >> info >> nature >> ancrage)) {
            break;
        }
        std::string recommande = Recommande(nature);
        std::string verdict = Verdict(recommande, ancrage);
        if (verdict == "SE DEROBE") {
            ++derobent;
        }
        if (verdict == "OK") {
            ++bienPlacees;
        }
        std::cout << info << ' ' << recommande << ' ' << verdict << '\n';
    }
    std::cout << "SE DEROBENT " << derobent << '\n';
    std::cout << "BIEN PLACEES " << bienPlacees << '\n';
    return 0;
}
