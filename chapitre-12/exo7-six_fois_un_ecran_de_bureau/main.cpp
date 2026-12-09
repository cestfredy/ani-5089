#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    long long refLargeur = 0;
    long long refHauteur = 0;
    long long refYeux = 0;
    long long refHertz = 0;
    int n = 0;
    if (!(std::cin >> refLargeur >> refHauteur >> refYeux >> refHertz >> n)) {
        n = 0;
    }
    long long reference = refLargeur * refHauteur * refYeux * refHertz;
    int plusLourds = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long largeur = 0;
        long long hauteur = 0;
        long long yeux = 0;
        long long hertz = 0;
        if (!(std::cin >> nom >> largeur >> hauteur >> yeux >> hertz)) {
            break;
        }
        long long debit = largeur * hauteur * yeux * hertz;
        long long rapport = 0;
        if (reference != 0) {
            rapport = debit * 100 / reference;
        }
        if (rapport >= 200) {
            ++plusLourds;
        }
        std::cout << nom << ' ' << debit << ' ' << rapport << '\n';
    }
    std::cout << "REFERENCE " << reference << '\n';
    std::cout << "PLUS LOURDS " << plusLourds << '\n';
    return 0;
}
