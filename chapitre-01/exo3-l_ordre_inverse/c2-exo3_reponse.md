# c2-exo3 : L'ordre inverse

## Réponse

Les deux ordres donnent :

- rotation puis translation : R p + t ;
- translation puis rotation : R (p + t) = R p + R t.

La différence vaut R t - t, et elle ne dépend pas du point. Les deux résultats coïncident donc exactement quand R t = t, c'est-à-dire quand la translation est parallèle à l'axe de rotation (ou nulle, ou quand la rotation est l'identité). Une rotation ne bouge pas les vecteurs portés par son axe.

Cas trouvé : rotation de 90° autour de y et translation (0, 2, 0), le long de y. L'écart est nul pour le point (0, 0, -1) comme pour (0,4 ; -1,3 ; 2,5), comme prévu. Dans le premier essai, la translation (1, 0, 0) est perpendiculaire à l'axe : les deux résultats sont à 1,414 m l'un de l'autre, c'est-à-dire la longueur de R t - t (√2 pour un quart de tour et 1 m).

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

Vec3 AppliquerAlEnvers(const Pose& p, Vec3 point) {
    return Tourner(p.orientation, point + p.position);
}

int main() {
    Pose pose;
    Vec3 point;
    bool lu = LirePose(pose) && LireVec(point);
    if (!lu) {
        return 1;
    }
    Vec3 a = Appliquer(pose, point);
    Vec3 b = AppliquerAlEnvers(pose, point);
    AfficherVec("rotation puis translation : ", a);
    AfficherVec("translation puis rotation : ", b);
    std::printf("ecart : %.6f m\n", Norme(a - b));
    return 0;
}
```

## Résultats

Entrée : `1 0 0 0 0.7071068 0 0.7071068 0 0 -1`

```text
rotation puis translation : (0.0000, 0.0000, 0.0000)
translation puis rotation : (-1.0000, 0.0000, -1.0000)
ecart : 1.414214 m
```

Entrée : `0 2 0 0 0.7071068 0 0.7071068 0 0 -1`

```text
rotation puis translation : (-1.0000, 2.0000, 0.0000)
translation puis rotation : (-1.0000, 2.0000, 0.0000)
ecart : 0.000000 m
```

Entrée : `0 2 0 0 0.7071068 0 0.7071068 0.4 -1.3 2.5`

```text
rotation puis translation : (2.5000, 0.7000, -0.4000)
translation puis rotation : (2.5000, 0.7000, -0.4000)
ecart : 0.000000 m
```
