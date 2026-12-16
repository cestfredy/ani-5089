#include <cstdlib>
#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    long long zone = 0;
    long long maximum = 0;
    int n = 0;
    if (!(std::cin >> zone >> maximum >> n)) {
        n = 0;
    }
    int morts = 0;
    long long ecart = 0;
    for (int i = 0; i < n; ++i) {
        long long manche = 0;
        if (!(std::cin >> manche)) {
            break;
        }
        long long absolue = std::llabs(manche);
        long long seuillee = 0;
        long long retiree = 0;
        if (absolue < zone) {
            ++morts;
        } else {
            seuillee = maximum * absolue / 1000;
            if (zone >= 1000) {
                retiree = maximum;
            } else {
                retiree = maximum * (absolue - zone) / (1000 - zone);
            }
        }
        if (manche < 0) {
            seuillee = -seuillee;
            retiree = -retiree;
        }
        ecart += std::llabs(seuillee - retiree);
        std::cout << seuillee << ' ' << retiree << '\n';
    }
    std::cout << "MORTS " << morts << '\n';
    std::cout << "ECART " << ecart << '\n';
    return 0;
}
