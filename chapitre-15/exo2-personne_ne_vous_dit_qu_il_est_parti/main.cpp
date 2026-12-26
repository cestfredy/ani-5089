#include <iostream>
#include <string>
#include <vector>

struct Hote {
    std::string nom;
    bool vu = false;
    long long dernier = 0;
};

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    long long peremption = 0;
    int h = 0;
    if (!(std::cin >> peremption >> h)) {
        h = 0;
    }
    std::vector<Hote> hotes;
    for (int i = 0; i < h; ++i) {
        Hote hote;
        if (!(std::cin >> hote.nom)) {
            break;
        }
        hotes.push_back(hote);
    }
    int b = 0;
    if (!(std::cin >> b)) {
        b = 0;
    }
    for (int i = 0; i < b; ++i) {
        long long instant = 0;
        std::string nom;
        if (!(std::cin >> instant >> nom)) {
            break;
        }
        for (Hote& hote : hotes) {
            if (hote.nom == nom) {
                hote.vu = true;
                hote.dernier = instant;
            }
        }
    }
    long long maintenant = 0;
    std::cin >> maintenant;
    int visibles = 0;
    int perdus = 0;
    for (const Hote& hote : hotes) {
        if (!hote.vu) {
            std::cout << hote.nom << " JAMAIS VU\n";
            continue;
        }
        long long age = maintenant - hote.dernier;
        std::string verdict = "PERDU";
        if (age <= peremption) {
            verdict = "VISIBLE";
            ++visibles;
        } else {
            ++perdus;
        }
        std::cout << hote.nom << ' ' << hote.dernier << ' ' << age << ' ' << verdict << '\n';
    }
    std::cout << "VISIBLES " << visibles << '\n';
    std::cout << "PERDUS " << perdus << '\n';
    return 0;
}
