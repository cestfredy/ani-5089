#include <cmath>
#include <cstdio>
#include <utility>

struct Mat4 {
    double m[4][4];
};

Mat4 Identite() {
    return {{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}}};
}

Mat4 InverseGenerale(Mat4 a) {
    Mat4 inv = Identite();
    for (int c = 0; c < 4; ++c) {
        int pivot = c;
        for (int r = c + 1; r < 4; ++r) {
            if (std::fabs(a.m[r][c]) > std::fabs(a.m[pivot][c])) {
                pivot = r;
            }
        }
        if (std::fabs(a.m[pivot][c]) < 1e-12) {
            return Identite();
        }
        for (int k = 0; k < 4; ++k) {
            std::swap(a.m[c][k], a.m[pivot][k]);
            std::swap(inv.m[c][k], inv.m[pivot][k]);
        }
        double d = a.m[c][c];
        for (int k = 0; k < 4; ++k) {
            a.m[c][k] /= d;
            inv.m[c][k] /= d;
        }
        for (int r = 0; r < 4; ++r) {
            if (r == c) {
                continue;
            }
            double f = a.m[r][c];
            for (int k = 0; k < 4; ++k) {
                a.m[r][k] -= f * a.m[c][k];
                inv.m[r][k] -= f * inv.m[c][k];
            }
        }
    }
    return inv;
}

double Det3(double a, double b, double c, double d, double e, double f, double g, double h,
            double i) {
    return a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g);
}

double Determinant(const Mat4& a) {
    double total = 0.0;
    double signe = 1.0;
    for (int c = 0; c < 4; ++c) {
        double mineur[9];
        int n = 0;
        for (int r = 1; r < 4; ++r) {
            for (int k = 0; k < 4; ++k) {
                if (k != c) {
                    mineur[n] = a.m[r][k];
                    n += 1;
                }
            }
        }
        double d = Det3(mineur[0], mineur[1], mineur[2], mineur[3], mineur[4], mineur[5],
                        mineur[6], mineur[7], mineur[8]);
        total += signe * a.m[0][c] * d;
        signe = -signe;
    }
    return total;
}

bool InverseQuiParle(const Mat4& a, Mat4& sortie, int image) {
    double d = Determinant(a);
    if (std::fabs(d) < 1e-9) {
        std::fprintf(stderr, "image %d : matrice de la tete non inversible (det = %g), "
                             "je garde la vue precedente\n", image, d);
        return false;
    }
    sortie = InverseGenerale(a);
    return true;
}

void Afficher(const char* titre, const Mat4& a) {
    std::printf("%s\n", titre);
    for (int i = 0; i < 4; ++i) {
        std::printf("  [%7.3f %7.3f %7.3f %7.3f]\n", a.m[i][0] + 0.0, a.m[i][1] + 0.0,
                    a.m[i][2] + 0.0, a.m[i][3] + 0.0);
    }
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    Mat4 tete = {{{0.0, 0.0, 1.0, 0.2}, {0.0, 1.0, 0.0, 1.6}, {0.0, 1.0, 0.0, 0.5},
                  {0.0, 0.0, 0.0, 1.0}}};
    Afficher("matrice de la tete (degeneree) :", tete);
    std::printf("determinant : %.6f\n", Determinant(tete));
    Mat4 vue = InverseGenerale(tete);
    Afficher("ce que rend l'inversion generale :", vue);
    Mat4 precedente = Identite();
    if (!InverseQuiParle(tete, precedente, 1234)) {
        std::printf("la version qui parle a refuse la matrice\n");
    }
    std::printf("fin du programme, code de retour 0\n");
    return 0;
}
