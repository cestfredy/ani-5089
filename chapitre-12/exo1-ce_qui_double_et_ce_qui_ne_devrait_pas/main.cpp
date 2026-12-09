#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n = 0;
    if (!(std::cin >> n)) {
        n = 0;
    }
    long long mono = 0;
    long long stereo = 0;
    for (int i = 0; i < n; ++i) {
        std::string poste;
        long long prix = 0;
        int depend = 0;
        if (!(std::cin >> poste >> prix >> depend)) {
            break;
        }
        long long bienEcrit = prix;
        if (depend == 1) {
            bienEcrit = prix * 2;
        }
        mono += prix;
        stereo += bienEcrit;
        std::cout << poste << ' ' << bienEcrit << '\n';
    }
    long long fautif = mono * 2;
    std::cout << "MONO " << mono << '\n';
    std::cout << "STEREO " << stereo << '\n';
    std::cout << "FAUTIF " << fautif << '\n';
    std::cout << "GASPILLE " << fautif - stereo << '\n';
    return 0;
}
