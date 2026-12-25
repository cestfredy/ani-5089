#include <iostream>
#include <string>

static std::string Verdict(long long pixels) {
    if (pixels < 10) {
        return "ILLISIBLE";
    }
    if (pixels < 20) {
        return "PENIBLE";
    }
    return "LISIBLE";
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    long long densite = 0;
    int n = 0;
    if (!(std::cin >> densite >> n)) {
        n = 0;
    }
    int lisibles = 0;
    int illisibles = 0;
    for (int i = 0; i < n; ++i) {
        std::string nom;
        long long hauteur = 0;
        long long distance = 0;
        if (!(std::cin >> nom >> hauteur >> distance)) {
            break;
        }
        long long angle = 0;
        long long pixels = 0;
        long long minimale = 0;
        if (distance != 0) {
            angle = hauteur * 5700 / distance;
            pixels = densite * angle / 100;
            minimale = distance / 57;
        }
        std::string verdict = Verdict(pixels);
        if (verdict == "LISIBLE") {
            ++lisibles;
        }
        if (verdict == "ILLISIBLE") {
            ++illisibles;
        }
        std::cout << nom << ' ' << angle << ' ' << pixels << ' ' << minimale << ' ' << verdict
                  << '\n';
    }
    std::cout << "LISIBLES " << lisibles << '\n';
    std::cout << "ILLISIBLES " << illisibles << '\n';
    return 0;
}
