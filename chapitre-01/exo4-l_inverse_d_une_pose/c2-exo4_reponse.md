# c2-exo4 : L'inverse d'une pose

## Réponse

`Inverser(pose)` est écrit à la main : l'orientation est le conjugué q* du quaternion, et la position est l'opposé de la position, tourné par ce conjugué.

Vérification sur le papier : appliquer l'inverse à R p + t donne R⁻¹ (R p + t) - R⁻¹ t = p.

Le programme applique la pose à un point, puis l'inverse au résultat, et affiche l'écart au point de départ. Il est de 1,2·10⁻⁸ m dans le premier essai et de 1,1·10⁻⁷ m dans le second. Ce n'est pas une erreur de l'inverse : c'est l'arrondi du quaternion d'entrée, tapé avec 7 décimales, donc pas exactement unitaire. Avec un quaternion calculé en double (exercice 5), l'écart tombe à 10⁻¹⁶ m.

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

Pose Inverser(const Pose& p) {
    Quat conjugue = Conjugue(p.orientation);
    return {Tourner(conjugue, -p.position), conjugue};
}

int main() {
    Pose pose;
    Vec3 point;
    bool lu = LirePose(pose) && LireVec(point);
    if (!lu) {
        return 1;
    }
    Pose inverse = Inverser(pose);
    Vec3 transforme = Appliquer(pose, point);
    Vec3 retour = Appliquer(inverse, transforme);
    AfficherPose("pose : ", pose);
    AfficherPose("inverse : ", inverse);
    AfficherVec("point de depart : ", point);
    AfficherVec("pose(point) : ", transforme);
    AfficherVec("inverse(pose(point)) : ", retour);
    std::printf("ecart au depart : %.3e m\n", Norme(retour - point));
    return 0;
}
```

## Résultats

Entrée : `0.2 1.6 0.5 0.0914087 0.1828175 0.2742262 0.9396926 0.3 -0.1 -2`

```text
pose : position (0.2000, 1.6000, 0.5000), orientation (0.0914, 0.1828, 0.2742, 0.9397)
inverse : position (-0.8879, -1.3723, -0.4225), orientation (-0.0914, -0.1828, -0.2742, 0.9397)
point de depart : (0.3000, -0.1000, -2.0000)
pose(point) : (-0.3044, 1.8244, -1.4481)
inverse(pose(point)) : (0.3000, -0.1000, -2.0000)
ecart au depart : 1.189e-08 m
```

Entrée : `-1 1.7 3 0 0.7071068 0 0.7071068 0 0 -1`

```text
pose : position (-1.0000, 1.7000, 3.0000), orientation (0.0000, 0.7071, 0.0000, 0.7071)
inverse : position (3.0000, -1.7000, 1.0000), orientation (0.0000, -0.7071, 0.0000, 0.7071)
point de depart : (0.0000, 0.0000, -1.0000)
pose(point) : (-2.0000, 1.7000, 3.0000)
inverse(pose(point)) : (0.0000, 0.0000, -1.0000)
ecart au depart : 1.064e-07 m
```
