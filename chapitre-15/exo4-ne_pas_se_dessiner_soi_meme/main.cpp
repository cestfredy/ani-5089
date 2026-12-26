#include <iostream>
#include <set>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::string moi;
    int n = 0;
    if (!(std::cin >> moi >> n)) {
        n = 0;
    }
    std::set<std::string> participants;
    int mesPaquets = 0;
    for (int i = 0; i < n; ++i) {
        std::string expediteur;
        if (!(std::cin >> expediteur)) {
            break;
        }
        std::string verdict = "DEJA VU";
        if (expediteur == moi) {
            verdict = "MOI";
            ++mesPaquets;
        } else if (participants.insert(expediteur).second) {
            verdict = "DESSINE";
        }
        std::cout << expediteur << ' ' << verdict << '\n';
    }
    std::cout << "PARTICIPANTS " << participants.size() << '\n';
    std::cout << "CUBES " << participants.size() * 3 << '\n';
    std::cout << "MES PAQUETS " << mesPaquets << '\n';
    return 0;
}
