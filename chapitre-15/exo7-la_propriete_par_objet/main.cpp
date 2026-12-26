#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::string hote;
    int n = 0;
    if (!(std::cin >> hote >> n)) {
        n = 0;
    }
    std::vector<std::pair<std::string, std::string>> objets;
    int refus = 0;
    for (int i = 0; i < n; ++i) {
        std::string acteur;
        std::string action;
        std::string objet;
        if (!(std::cin >> acteur >> action >> objet)) {
            break;
        }
        std::string* proprietaire = nullptr;
        for (auto& o : objets) {
            if (o.first == objet) {
                proprietaire = &o.second;
            }
        }
        if (proprietaire == nullptr) {
            objets.push_back({objet, hote});
            proprietaire = &objets.back().second;
        }
        std::string verdict;
        if (action == "SAISIR") {
            if (*proprietaire == hote) {
                verdict = "ACCORDE";
                *proprietaire = acteur;
            } else if (*proprietaire == acteur) {
                verdict = "DEJA A VOUS";
                ++refus;
            } else {
                verdict = "TENU PAR " + *proprietaire;
                ++refus;
            }
        } else {
            if (*proprietaire == acteur) {
                verdict = "RENDU";
                *proprietaire = hote;
            } else {
                verdict = "PAS A VOUS";
                ++refus;
            }
        }
        std::cout << i + 1 << ' ' << acteur << ' ' << action << ' ' << objet << ' ' << verdict
                  << '\n';
    }
    int libres = 0;
    for (const auto& o : objets) {
        if (o.second == hote) {
            ++libres;
        }
    }
    std::cout << "REFUS " << refus << '\n';
    std::cout << "LIBRES " << libres << '\n';
    return 0;
}
