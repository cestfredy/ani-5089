#include <cmath>
#include <cstdio>

struct Mat4 {
    double m[4][4];
};

const double PI = 3.14159265358979323846;

Mat4 Produit(const Mat4& a, const Mat4& b) {
    Mat4 r = {};
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            for (int k = 0; k < 4; ++k) {
                r.m[i][j] += a.m[i][k] * b.m[k][j];
            }
        }
    }
    return r;
}

Mat4 Translation(double x, double y, double z) {
    return {{{1, 0, 0, x}, {0, 1, 0, y}, {0, 0, 1, z}, {0, 0, 0, 1}}};
}

Mat4 RotationY(double degres) {
    double a = degres * PI / 180.0;
    double c = std::cos(a);
    double s = std::sin(a);
    return {{{c, 0, s, 0}, {0, 1, 0, 0}, {-s, 0, c, 0}, {0, 0, 0, 1}}};
}

double Net(double v) {
    if (std::fabs(v) < 5e-5) {
        return 0.0;
    }
    return v;
}

void Afficher(const char* nom, const Mat4& m) {
    double avantX = -m.m[0][2];
    double avantZ = -m.m[2][2];
    std::printf("%s\n", nom);
    std::printf("  position finale : x = %.2f m, z = %.2f m\n", Net(m.m[0][3]), Net(m.m[2][3]));
    std::printf("  le telephone regarde vers (%.0f, %.0f) en (x, z)\n", Net(avantX), Net(avantZ));
}

int main() {
    Mat4 r = RotationY(90.0);
    Mat4 t = Translation(0.0, 0.0, -0.20);
    std::printf("depart : x = 0, z = 0, le telephone regarde vers (0, -1)\n");
    Afficher("R * T : je tourne d'un quart de tour a gauche, puis j'avance de 20 cm",
             Produit(r, t));
    Afficher("T * R : j'avance de 20 cm, puis je tourne d'un quart de tour a gauche",
             Produit(t, r));
    return 0;
}
