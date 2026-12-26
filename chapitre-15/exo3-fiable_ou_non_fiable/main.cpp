#include <iostream>
#include <string>

static std::string Nature(const std::string& donnee) {
    if (donnee == "POSE_TETE" || donnee == "POSE_MAINS") {
        return "ETAT";
    }
    if (donnee == "OBJET_PRIS" || donnee == "MUR_POSE" || donnee == "ARRIVEE") {
        return "EVENEMENT";
    }
    return "INCONNUE";
}

static std::string Verdict(const std::string& nature, const std::string& canal) {
    if (nature == "INCONNUE") {
        return "INCONNU";
    }
    if (nature == "ETAT" && canal == "FIABLE") {
        return "TROP CHER";
    }
    if (nature == "EVENEMENT" && canal == "NON_FIABLE") {
        return "PERDU UN JOUR";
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
    int fautes = 0;
    int correctes = 0;
    for (int i = 0; i < n; ++i) {
        std::string donnee;
        std::string canal;
        if (!(std::cin >> donnee >> canal)) {
            break;
        }
        std::string nature = Nature(donnee);
        std::string verdict = Verdict(nature, canal);
        if (verdict == "OK") {
            ++correctes;
        } else if (verdict != "INCONNU") {
            ++fautes;
        }
        std::cout << donnee << ' ' << nature << ' ' << verdict << '\n';
    }
    std::cout << "FAUTES " << fautes << '\n';
    std::cout << "CORRECTES " << correctes << '\n';
    return 0;
}
