#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    long long minimale = 0;
    int n = 0;
    if (!(std::cin >> minimale >> n)) {
        n = 0;
    }
    int planchers = 0;
    int dangereux = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long distance = 0;
        if (!(std::cin >> nom >> distance)) {
            break;
        }
        long long retenue = distance;
        if (minimale > retenue) {
            retenue = minimale;
        }
        long long avecPlancher = 0;
        if (retenue != 0) {
            avecPlancher = minimale * 1000 / retenue;
        }
        std::string sansPlancher = "INFINI";
        if (distance != 0) {
            long long gain = minimale * 1000 / distance;
            sansPlancher = std::to_string(gain);
            if (gain >= 10000) {
                ++dangereux;
            }
        } else {
            ++dangereux;
        }
        std::string verdict = "OK";
        if (distance < minimale) {
            verdict = "PLANCHER";
            ++planchers;
        }
        std::cout << nom << ' ' << avecPlancher << ' ' << sansPlancher << ' ' << verdict << '\n';
    }
    std::cout << "PLANCHERS " << planchers << '\n';
    std::cout << "DANGEREUX " << dangereux << '\n';
    return 0;
}
