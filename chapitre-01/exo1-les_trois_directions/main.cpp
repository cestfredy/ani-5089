#include <cmath>
#include <cstdio>
#include <iostream>

struct Vec3 {
    double x;
    double y;
    double z;
};

Vec3 Avant() {
    return {0.0, 0.0, -1.0};
}

Vec3 Haut() {
    return {0.0, 1.0, 0.0};
}

Vec3 Droite() {
    return {1.0, 0.0, 0.0};
}

double Scalaire(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

double Net(double v) {
    if (std::fabs(v) < 5e-5) {
        return 0.0;
    }
    return v;
}

int main() {
    Vec3 p;
    std::cin >> p.x >> p.y >> p.z;
    if (!std::cin) {
        return 1;
    }
    std::printf("%.4f\n", Net(Scalaire(p, Avant())));
    std::printf("%.4f\n", Net(Scalaire(p, Haut())));
    std::printf("%.4f\n", Net(Scalaire(p, Droite())));
    return 0;
}
