#include <algorithm>
#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n = 0;
    if (!(std::cin >> n)) {
        n = 0;
    }
    long long economises = 0;
    int suspectes = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long objets = 0;
        long long groupes = 0;
        long long elimines = 0;
        if (!(std::cin >> nom >> objets >> groupes >> elimines)) {
            break;
        }
        long long restants = std::max(0LL, objets - elimines);
        long long sansInstances = restants * 2;
        long long avecInstances = std::min(groupes, restants) * 2;
        economises += sansInstances - avecInstances;
        bool absentes = elimines == 0;
        if (absentes) {
            ++suspectes;
        }
        std::cout << nom << ' ' << restants << ' ' << sansInstances << ' ' << avecInstances << ' '
                  << (absentes ? "AABB ABSENTES" : "OK") << '\n';
    }
    std::cout << "ECONOMISES " << economises << '\n';
    std::cout << "SUSPECTES " << suspectes << '\n';
    return 0;
}
