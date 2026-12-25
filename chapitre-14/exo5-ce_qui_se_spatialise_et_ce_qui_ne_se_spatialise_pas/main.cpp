#include <iostream>
#include <string>

static int Attendu(const std::string& son) {
    if (son == "PORTE_QUI_GRINCE" || son == "PAS_DANS_LE_COULOIR" || son == "PLUIE") {
        return 1;
    }
    if (son == "MUSIQUE_AMBIANCE" || son == "CLIC_INTERFACE" || son == "VOIX_NARRATION") {
        return 0;
    }
    return -1;
}

static std::string Verdict(const std::string& son, int spatialise, long long portee,
                           long long salle) {
    int attendu = Attendu(son);
    if (attendu < 0) {
        return "INCONNU";
    }
    if (attendu == 1 && spatialise == 0) {
        return "A SPATIALISER";
    }
    if (attendu == 0 && spatialise != 0) {
        return "SPATIALISE A TORT";
    }
    if (attendu == 1 && portee > 5 * salle) {
        return "PORTEE TROP GRANDE";
    }
    return "OK";
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    long long salle = 0;
    int n = 0;
    if (!(std::cin >> salle >> n)) {
        n = 0;
    }
    int fautes = 0;
    int correctes = 0;
    for (int i = 0; i < n; ++i) {
        std::string son;
        int spatialise = 0;
        long long portee = 0;
        if (!(std::cin >> son >> spatialise >> portee)) {
            break;
        }
        std::string verdict = Verdict(son, spatialise, portee, salle);
        if (verdict == "OK") {
            ++correctes;
        } else if (verdict != "INCONNU") {
            ++fautes;
        }
        std::cout << son << ' ' << verdict << '\n';
    }
    std::cout << "FAUTES " << fautes << '\n';
    std::cout << "CORRECTES " << correctes << '\n';
    return 0;
}
