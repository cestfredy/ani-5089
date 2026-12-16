#include <iostream>

const long long PAS_MAXIMUM = 250000;

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    long long vitesse = 0;
    long long defaut = 0;
    int n = 0;
    if (!(std::cin >> vitesse >> defaut >> n)) {
        n = 0;
    }
    int bornes = 0;
    long long total = 0;
    for (int i = 0; i < n; ++i) {
        long long pas = 0;
        if (!(std::cin >> pas)) {
            break;
        }
        bool borne = pas < 0 || pas > PAS_MAXIMUM;
        if (borne) {
            pas = defaut;
            ++bornes;
        }
        long long distance = vitesse * pas / 1000000;
        total += distance;
        std::cout << pas << ' ' << distance << ' ' << (borne ? "BORNE" : "OK") << '\n';
    }
    std::cout << "BORNES " << bornes << '\n';
    std::cout << "TOTAL " << total << '\n';
    return 0;
}
