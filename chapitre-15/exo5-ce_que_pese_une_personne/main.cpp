#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    long long octetsPose = 0;
    long long posesParPersonne = 0;
    long long entete = 0;
    int n = 0;
    if (!(std::cin >> octetsPose >> posesParPersonne >> entete >> n)) {
        n = 0;
    }
    long long poids = octetsPose * posesParPersonne + entete;
    long long maximum = 0;
    long long minimum = 0;
    int cas = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long personnes = 0;
        long long cadence = 0;
        if (!(std::cin >> nom >> personnes >> cadence)) {
            break;
        }
        long long debit = poids * personnes * cadence;
        if (cas == 0 || debit > maximum) {
            maximum = debit;
        }
        if (cas == 0 || debit < minimum) {
            minimum = debit;
        }
        ++cas;
        std::cout << nom << ' ' << poids << ' ' << debit << ' ' << debit * 100 / 1024 << '\n';
    }
    long long rapport = 0;
    if (cas > 0 && minimum != 0) {
        rapport = maximum * 100 / minimum;
    }
    std::cout << "MAXIMUM " << maximum << '\n';
    std::cout << "RAPPORT " << rapport << '\n';
    return 0;
}
