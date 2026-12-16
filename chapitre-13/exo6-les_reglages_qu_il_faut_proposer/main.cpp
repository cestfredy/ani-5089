#include <iostream>
#include <string>

static std::string Verdict(const std::string& deplacement, const std::string& rotation,
                           int vignettage, int avant) {
    if (deplacement == "CONTINU") {
        return "PAS DE TELEPORTATION";
    }
    if (rotation == "CONTINUE") {
        return "PAS DE CRANS";
    }
    if (deplacement != "LES_DEUX" || rotation != "LES_DEUX") {
        return "PAS DE CHOIX";
    }
    if (vignettage == 0) {
        return "PAS DE VIGNETTAGE";
    }
    if (avant == 0) {
        return "REGLAGES CACHES";
    }
    return "ACCESSIBLE";
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n = 0;
    if (!(std::cin >> n)) {
        n = 0;
    }
    int accessibles = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        std::string deplacement;
        std::string rotation;
        int vignettage = 0;
        int avant = 0;
        if (!(std::cin >> nom >> deplacement >> rotation >> vignettage >> avant)) {
            break;
        }
        std::string verdict = Verdict(deplacement, rotation, vignettage, avant);
        if (verdict == "ACCESSIBLE") {
            ++accessibles;
        }
        std::cout << nom << ' ' << verdict << '\n';
    }
    std::cout << "ACCESSIBLES " << accessibles << '\n';
    return 0;
}
