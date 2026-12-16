#include <iostream>
#include <string>

static long long RacineEntiere(long long v) {
    if (v <= 0) {
        return 0;
    }
    long long bas = 0;
    long long haut = 3037000499LL;
    long long r = 0;
    while (bas <= haut) {
        long long m = bas + (haut - bas) / 2;
        if (m * m <= v) {
            r = m;
            bas = m + 1;
        } else {
            haut = m - 1;
        }
    }
    return r;
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n = 0;
    if (!(std::cin >> n)) {
        n = 0;
    }
    int verticaux = 0;
    int utilisables = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long x = 0;
        long long y = 0;
        long long z = 0;
        if (!(std::cin >> nom >> x >> y >> z)) {
            break;
        }
        y = 0;
        long long longueur = RacineEntiere(x * x + y * y + z * z);
        if (longueur <= 100) {
            ++verticaux;
            std::cout << nom << " REGARD VERTICAL\n";
            continue;
        }
        ++utilisables;
        long long ax = x * 1000 / longueur;
        long long az = z * 1000 / longueur;
        long long dx = -az;
        long long dz = ax;
        std::cout << nom << ' ' << ax << ' ' << az << ' ' << dx << ' ' << dz << '\n';
    }
    std::cout << "VERTICAUX " << verticaux << '\n';
    std::cout << "UTILISABLES " << utilisables << '\n';
    return 0;
}
