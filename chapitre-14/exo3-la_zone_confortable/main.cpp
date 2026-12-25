#include <iostream>
#include <string>

static std::string Verdict(long long distance, long long caracteres) {
    if (distance < 750) {
        return "TROP PRES";
    }
    if (distance > 3000) {
        return "TROP LOIN";
    }
    if (caracteres > 100) {
        return "TROP DENSE";
    }
    return "OK";
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n = 0;
    if (!(std::cin >> n)) {
        n = 0;
    }
    int confortables = 0;
    int tropPres = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long distance = 0;
        long long caracteres = 0;
        if (!(std::cin >> nom >> distance >> caracteres)) {
            break;
        }
        std::string verdict = Verdict(distance, caracteres);
        if (verdict == "OK") {
            ++confortables;
        }
        if (verdict == "TROP PRES") {
            ++tropPres;
        }
        std::cout << nom << ' ' << verdict << '\n';
    }
    std::cout << "CONFORTABLES " << confortables << '\n';
    std::cout << "TROP PRES " << tropPres << '\n';
    return 0;
}
