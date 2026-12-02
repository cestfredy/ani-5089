#include <iostream>
#include <set>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int e = 0;
    if (!(std::cin >> e)) {
        e = 0;
    }
    std::set<std::string> offertes;
    int annoncees = 0;
    for (int i = 0; i < e; ++i) {
        std::string extension;
        if (!(std::cin >> extension)) {
            break;
        }
        offertes.insert(extension);
        ++annoncees;
    }
    int f = 0;
    if (!(std::cin >> f)) {
        f = 0;
    }
    int renoncees = 0;
    for (int i = 0; i < f; ++i) {
        std::string fonction;
        std::string extension;
        if (!(std::cin >> fonction >> extension)) {
            break;
        }
        if (offertes.count(extension) != 0) {
            std::cout << fonction << " DISPONIBLE\n";
        } else {
            std::cout << fonction << " RENONCEE\n";
            ++renoncees;
        }
    }
    std::cout << "OFFERTES " << annoncees << '\n';
    std::cout << "RENONCEES " << renoncees << '\n';
    return 0;
}
