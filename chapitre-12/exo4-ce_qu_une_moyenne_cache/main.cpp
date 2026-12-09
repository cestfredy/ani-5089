#include <algorithm>
#include <iostream>
#include <vector>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    long long budget = 0;
    int n = 0;
    if (!(std::cin >> budget >> n)) {
        n = 0;
    }
    std::vector<long long> durees;
    for (int i = 0; i < n; ++i) {
        long long d = 0;
        if (!(std::cin >> d)) {
            break;
        }
        durees.push_back(d);
    }

    long long moyenne = 0;
    long long mediane = 0;
    long long maximum = 0;
    long long depassements = 0;
    long long pireSuite = 0;
    if (!durees.empty()) {
        long long somme = 0;
        long long suite = 0;
        maximum = durees[0];
        for (long long d : durees) {
            somme += d;
            maximum = std::max(maximum, d);
            if (d > budget) {
                ++depassements;
                ++suite;
                pireSuite = std::max(pireSuite, suite);
            } else {
                suite = 0;
            }
        }
        long long nombre = (long long)durees.size();
        moyenne = somme / nombre;
        std::vector<long long> triees = durees;
        std::sort(triees.begin(), triees.end());
        size_t milieu = triees.size() / 2;
        if (triees.size() % 2 == 1) {
            mediane = triees[milieu];
        } else {
            mediane = (triees[milieu - 1] + triees[milieu]) / 2;
        }
    }
    std::cout << "MOYENNE " << moyenne << '\n';
    std::cout << "MEDIANE " << mediane << '\n';
    std::cout << "MAXIMUM " << maximum << '\n';
    std::cout << "DEPASSEMENTS " << depassements << '\n';
    std::cout << "PIRE SUITE " << pireSuite << '\n';
    return 0;
}
