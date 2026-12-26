#include <iostream>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    long long images = 0;
    int n = 0;
    if (!(std::cin >> images >> n)) {
        n = 0;
    }
    std::vector<long long> positions;
    for (int i = 0; i < n; ++i) {
        long long p = 0;
        if (!(std::cin >> p)) {
            break;
        }
        positions.push_back(p);
    }
    long long numero = 0;
    long long saut = 0;
    size_t recues = positions.size();
    for (size_t s = 1; s < recues; ++s) {
        long long depart = positions[s - 1];
        long long arrivee = positions[s];
        long long ecart = arrivee - depart;
        if (ecart < 0) {
            ecart = -ecart;
        }
        if (ecart > saut) {
            saut = ecart;
        }
        for (long long i = 0; i < images; ++i) {
            long long fraction = i * 1000 / images;
            long long position = depart + (arrivee - depart) * i / images;
            std::cout << numero << ' ' << fraction << ' ' << position << '\n';
            ++numero;
        }
    }
    if (!positions.empty()) {
        std::cout << numero << " 1000 " << positions.back() << '\n';
        ++numero;
    }
    std::cout << "IMAGES " << numero << '\n';
    std::cout << "SAUT " << saut << '\n';
    return 0;
}
