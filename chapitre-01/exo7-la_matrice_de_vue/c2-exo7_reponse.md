# c2-exo7 : La matrice de vue

## Réponse

Il y a deux façons d'obtenir la matrice de vue d'un œil à partir de sa pose :

1. construire la matrice 4×4 de la pose, puis l'inverser par une inversion générale (Gauss-Jordan avec pivot partiel) ;
2. construire directement la matrice du conjugué du quaternion, avec la position opposée tournée par ce conjugué, comme le module.

Sur une pose normale, les seize coefficients sont les mêmes, à 1,1·10⁻¹⁶ près.

J'ai ensuite passé une pose dégénérée, avec un quaternion nul (ce qu'on obtient par exemple avec une pose jamais initialisée). Sa matrice n'a que des zéros dans la partie rotation, donc son déterminant est nul et elle n'est pas inversible. Mon inversion générale a le garde-fou décrit dans le cours : quand le pivot est nul, elle rend l'identité. Elle ne signale rien. Le programme continue, et la caméra se retrouve à l'origine du monde, au sol, sans aucun message. C'est la faute qui ne plante pas et qui se voit seulement dans le casque.

La construction directe, elle, rend une matrice visiblement fausse (rotation nulle), qui donnerait une image vide ou absurde. On voit donc tout de suite qu'il y a un problème, au lieu d'une image plausible mais fausse.

## Code

Fichier : [`main.cpp`](main.cpp)

```cpp
#include <cmath>
#include <cstdio>
#include <iostream>
#include <utility>

struct Vec3 {
    double x;
    double y;
    double z;
};

struct Quat {
    double x;
    double y;
    double z;
    double w;
};

struct Pose {
    Vec3 position;
    Quat orientation;
};

const double PI = 3.14159265358979323846;

double Rad(double deg) {
    return deg * PI / 180.0;
}

double Deg(double rad) {
    return rad * 180.0 / PI;
}

double Net(double v) {
    if (std::fabs(v) < 5e-5) {
        return 0.0;
    }
    return v;
}

Vec3 operator+(Vec3 a, Vec3 b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

Vec3 operator-(Vec3 a, Vec3 b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

Vec3 operator-(Vec3 a) {
    return {-a.x, -a.y, -a.z};
}

Vec3 operator*(Vec3 a, double s) {
    return {a.x * s, a.y * s, a.z * s};
}

double Scalaire(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 Vectoriel(Vec3 a, Vec3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

double Norme(Vec3 a) {
    return std::sqrt(Scalaire(a, a));
}

Quat Mul(Quat a, Quat b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
            a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
            a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}

Quat Conjugue(Quat q) {
    return {-q.x, -q.y, -q.z, q.w};
}

Quat Normaliser(Quat q) {
    double n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return {q.x / n, q.y / n, q.z / n, q.w / n};
}

Quat AxeAngle(Vec3 axe, double angle) {
    axe = axe * (1.0 / Norme(axe));
    double s = std::sin(angle / 2.0);
    return {axe.x * s, axe.y * s, axe.z * s, std::cos(angle / 2.0)};
}

Vec3 Tourner(Quat q, Vec3 v) {
    Vec3 u = {q.x, q.y, q.z};
    Vec3 t = Vectoriel(u, v) * 2.0;
    return v + t * q.w + Vectoriel(u, t);
}

Vec3 Appliquer(const Pose& p, Vec3 point) {
    return Tourner(p.orientation, point) + p.position;
}

void AfficherVec(const char* nom, Vec3 v) {
    std::printf("%s(%.4f, %.4f, %.4f)\n", nom, Net(v.x), Net(v.y), Net(v.z));
}

void AfficherPose(const char* nom, const Pose& p) {
    std::printf("%sposition (%.4f, %.4f, %.4f), orientation (%.4f, %.4f, %.4f, %.4f)\n", nom,
                Net(p.position.x), Net(p.position.y), Net(p.position.z), Net(p.orientation.x),
                Net(p.orientation.y), Net(p.orientation.z), Net(p.orientation.w));
}

bool LirePose(Pose& p) {
    std::cin >> p.position.x >> p.position.y >> p.position.z;
    std::cin >> p.orientation.x >> p.orientation.y >> p.orientation.z >> p.orientation.w;
    return (bool)std::cin;
}

bool LireVec(Vec3& v) {
    std::cin >> v.x >> v.y >> v.z;
    return (bool)std::cin;
}

struct Mat4 {
    double m[4][4];
};

Mat4 MatriceDePose(Vec3 t, Quat q) {
    double x = q.x;
    double y = q.y;
    double z = q.z;
    double w = q.w;
    Mat4 r = {{{w * w + x * x - y * y - z * z, 2 * (x * y - w * z), 2 * (x * z + w * y), t.x},
               {2 * (x * y + w * z), w * w - x * x + y * y - z * z, 2 * (y * z - w * x), t.y},
               {2 * (x * z - w * y), 2 * (y * z + w * x), w * w - x * x - y * y + z * z, t.z},
               {0.0, 0.0, 0.0, 1.0}}};
    return r;
}

Mat4 InverseGenerale(Mat4 a) {
    Mat4 inv = {{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}}};
    for (int c = 0; c < 4; ++c) {
        int pivot = c;
        for (int r = c + 1; r < 4; ++r) {
            if (std::fabs(a.m[r][c]) > std::fabs(a.m[pivot][c])) {
                pivot = r;
            }
        }
        if (std::fabs(a.m[pivot][c]) < 1e-12) {
            return {{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}}};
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

Mat4 VueDirecte(const Pose& p) {
    Quat conjugue = Conjugue(p.orientation);
    return MatriceDePose(Tourner(conjugue, -p.position), conjugue);
}

void AfficherMat(const char* titre, const Mat4& a) {
    std::printf("%s\n", titre);
    for (int i = 0; i < 4; ++i) {
        std::printf("  [%9.6f %9.6f %9.6f %9.6f]\n", Net(a.m[i][0]), Net(a.m[i][1]),
                    Net(a.m[i][2]), Net(a.m[i][3]));
    }
}

double EcartMax(const Mat4& a, const Mat4& b) {
    double e = 0.0;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            e = std::fmax(e, std::fabs(a.m[i][j] - b.m[i][j]));
        }
    }
    return e;
}

void Comparer(const char* nom, const Pose& p) {
    std::printf("=== %s ===\n", nom);
    AfficherPose("pose : ", p);
    Mat4 generale = InverseGenerale(MatriceDePose(p.position, p.orientation));
    Mat4 directe = VueDirecte(p);
    AfficherMat("inversion generale :", generale);
    AfficherMat("construction directe :", directe);
    std::printf("ecart max sur les 16 coefficients : %.3e\n\n", EcartMax(generale, directe));
}

int main() {
    Comparer("pose normale", {{0.2, 1.6, 0.5}, AxeAngle({1.0, 2.0, 3.0}, Rad(40.0))});
    Comparer("pose degeneree : quaternion nul", {{0.2, 1.6, 0.5}, {0.0, 0.0, 0.0, 0.0}});
    return 0;
}
```

## Résultats

```text
=== pose normale ===
pose : position (0.2000, 1.6000, 0.5000), orientation (0.0914, 0.1828, 0.2742, 0.9397)
inversion generale :
  [ 0.782756  0.548799 -0.293451 -0.887904]
  [-0.481954  0.832889  0.272059 -1.372261]
  [ 0.393718 -0.071526  0.916444 -0.422525]
  [ 0.000000  0.000000  0.000000  1.000000]
construction directe :
  [ 0.782756  0.548799 -0.293451 -0.887904]
  [-0.481954  0.832889  0.272059 -1.372261]
  [ 0.393718 -0.071526  0.916444 -0.422525]
  [ 0.000000  0.000000  0.000000  1.000000]
ecart max sur les 16 coefficients : 1.110e-16

=== pose degeneree : quaternion nul ===
pose : position (0.2000, 1.6000, 0.5000), orientation (0.0000, 0.0000, 0.0000, 0.0000)
inversion generale :
  [ 1.000000  0.000000  0.000000  0.000000]
  [ 0.000000  1.000000  0.000000  0.000000]
  [ 0.000000  0.000000  1.000000  0.000000]
  [ 0.000000  0.000000  0.000000  1.000000]
construction directe :
  [ 0.000000  0.000000  0.000000 -0.200000]
  [ 0.000000  0.000000  0.000000 -1.600000]
  [ 0.000000  0.000000  0.000000 -0.500000]
  [ 0.000000  0.000000  0.000000  1.000000]
ecart max sur les 16 coefficients : 1.600e+00
```
