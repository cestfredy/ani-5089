#include <iostream>
#include <map>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n = 0;
    if (!(std::cin >> n)) {
        n = 0;
    }
    std::map<std::string, long long> derniers;
    int appliques = 0;
    int jetes = 0;
    for (int i = 0; i < n; ++i) {
        std::string expediteur;
        long long numero = 0;
        if (!(std::cin >> expediteur >> numero)) {
            break;
        }
        long long& dernier = derniers[expediteur];
        std::string verdict = "JETE";
        if (numero > dernier) {
            dernier = numero;
            verdict = "APPLIQUE";
            ++appliques;
        } else {
            ++jetes;
        }
        std::cout << i + 1 << ' ' << expediteur << ' ' << numero << ' ' << verdict << '\n';
    }
    std::cout << "APPLIQUES " << appliques << '\n';
    std::cout << "JETES " << jetes << '\n';
    return 0;
}
