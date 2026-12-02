#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    const char* chemins[4] = {"ENV", "LOADER", "DIRECT", "SIM"};
    int n = 0;
    if (!(std::cin >> n)) {
        n = 0;
    }
    int casques = 0;
    int replis = 0;
    int refus = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        int aboutit[4] = {0, 0, 0, 0};
        if (!(std::cin >> nom >> aboutit[0] >> aboutit[1] >> aboutit[2] >> aboutit[3])) {
            break;
        }
        int retenu = -1;
        for (int c = 0; c < 4 && retenu < 0; ++c) {
            if (aboutit[c] != 0) {
                retenu = c;
            }
        }
        if (retenu < 0) {
            std::cout << nom << " AUCUN\n";
            ++refus;
            continue;
        }
        if (retenu == 3) {
            ++replis;
        } else {
            ++casques;
        }
        std::cout << nom << ' ' << chemins[retenu] << '\n';
    }
    std::cout << "CASQUES " << casques << '\n';
    std::cout << "REPLIS " << replis << '\n';
    std::cout << "REFUS " << refus << '\n';
    return 0;
}
