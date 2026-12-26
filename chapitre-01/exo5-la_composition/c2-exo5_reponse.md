# c2-exo5 : La composition

## Réponse

Composer deux poses, c'est d'abord placer l'enfant dans le repère du parent : la position est la position de l'enfant passée par la pose du parent, et l'orientation est le produit parent × enfant. Le parent est toujours écrit à gauche : avec le produit de Hamilton, le quaternion de droite est appliqué en premier.

Je prends A (90° autour de y, puis 1 m en x) et B (30° autour de x, puis (0, 1, -2)). J'applique au point (0,5 ; -0,2 ; 1) d'une part la pose composée, d'autre part B puis A. Les deux points sont identiques à 1,1·10⁻¹⁶ m près, c'est-à-dire l'arrondi du double.

## Code

Fichier : [`main.cpp`](main.cpp)

```cpp
#include <cmath>
#include <cstdio>
#include <iostream>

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

Pose Composer(const Pose& parent, const Pose& enfant) {
    Vec3 position = Appliquer(parent, enfant.position);
    Quat orientation = Normaliser(Mul(parent.orientation, enfant.orientation));
    return {position, orientation};
}

int main() {
    Pose a = {{1.0, 0.0, 0.0}, AxeAngle({0.0, 1.0, 0.0}, Rad(90.0))};
    Pose b = {{0.0, 1.0, -2.0}, AxeAngle({1.0, 0.0, 0.0}, Rad(30.0))};
    Vec3 p = {0.5, -0.2, 1.0};

    Pose ab = Composer(a, b);
    Vec3 compose = Appliquer(ab, p);
    Vec3 successif = Appliquer(a, Appliquer(b, p));

    AfficherPose("A : ", a);
    AfficherPose("B : ", b);
    AfficherPose("A puis B compose : ", ab);
    AfficherVec("point : ", p);
    AfficherVec("composer puis appliquer : ", compose);
    AfficherVec("appliquer B puis A : ", successif);
    std::printf("ecart : %.3e m\n", Norme(compose - successif));
    return 0;
}
```

## Résultats

```text
A : position (1.0000, 0.0000, 0.0000), orientation (0.0000, 0.7071, 0.0000, 0.7071)
B : position (0.0000, 1.0000, -2.0000), orientation (0.2588, 0.0000, 0.0000, 0.9659)
A puis B compose : position (-1.0000, 1.0000, 0.0000), orientation (0.1830, 0.6830, -0.1830, 0.6830)
point : (0.5000, -0.2000, 1.0000)
composer puis appliquer : (-0.2340, 0.3268, -0.5000)
appliquer B puis A : (-0.2340, 0.3268, -0.5000)
ecart : 1.110e-16 m
```
