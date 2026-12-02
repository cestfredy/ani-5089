#include <iostream>
#include <string>

struct Etat {
    bool session = false;
    bool exigences = false;
    bool device = false;
    bool complet = false;
};

static std::string Geste(Etat& etat, const std::string& geste) {
    if (geste == "SESSION") {
        if (etat.session) {
            return "DEJA CREEE";
        }
        etat.session = true;
        return "OK";
    }
    if (geste == "EXIGENCES") {
        if (!etat.session) {
            return "PAS DE SESSION";
        }
        etat.exigences = true;
        return "OK";
    }
    if (geste == "DEVICE") {
        if (etat.device) {
            return "DEJA CREE";
        }
        if (!etat.session) {
            return "SANS SESSION";
        }
        etat.device = true;
        etat.complet = etat.exigences;
        if (!etat.complet) {
            return "EXIGENCES IGNOREES";
        }
        return "OK";
    }
    if (!etat.device) {
        return "PAS DE DEVICE";
    }
    if (!etat.complet) {
        return "LIAISON ECHOUE";
    }
    return "OK";
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n = 0;
    if (!(std::cin >> n)) {
        n = 0;
    }
    Etat etat;
    int fautes = 0;
    int repli = 0;
    for (int i = 1; i <= n; ++i) {
        std::string geste;
        if (!(std::cin >> geste)) {
            break;
        }
        std::string verdict = Geste(etat, geste);
        if (verdict != "OK") {
            ++fautes;
        }
        if (verdict == "LIAISON ECHOUE") {
            repli = 1;
        }
        std::cout << i << ' ' << geste << ' ' << verdict << '\n';
    }
    std::cout << "FAUTES " << fautes << '\n';
    std::cout << "REPLI " << repli << '\n';
    return 0;
}
