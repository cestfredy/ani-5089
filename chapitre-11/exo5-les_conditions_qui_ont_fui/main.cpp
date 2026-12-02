#include <iostream>
#include <string>

static std::string Verdict(const std::string& zone, long long branches) {
    if (branches == 0) {
        return "OK";
    }
    if (zone == "BOUCLE" || zone == "SCENE") {
        return "A FUI";
    }
    long long quota = 0;
    if (zone == "FABRIQUE") {
        quota = 1;
    } else if (zone == "INIT") {
        quota = 3;
    }
    if (branches > quota) {
        return "TROP";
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
    int fuites = 0;
    long long total = 0;
    for (int i = 0; i < n; ++i) {
        std::string fichier;
        std::string zone;
        long long branches = 0;
        if (!(std::cin >> fichier >> zone >> branches)) {
            break;
        }
        std::string verdict = Verdict(zone, branches);
        if (verdict == "A FUI") {
            ++fuites;
        }
        total += branches;
        std::cout << fichier << ' ' << verdict << '\n';
    }
    std::cout << "FUITES " << fuites << '\n';
    std::cout << "BRANCHES " << total << '\n';
    return 0;
}
