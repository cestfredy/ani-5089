# c2-exo9 : Le chemin court

## Réponse

La vitesse angulaire moyenne entre q0 et q1, séparés de dt, se calcule à partir du delta d = q1 × q0*. Si d est le quaternion d'un angle θ autour d'un axe u, la vitesse vaut u·θ / dt. Le forçage du chemin court tient en trois lignes : si d.w < 0, je prends -d, qui décrit la même rotation mais par le petit angle.

Pour le casser, il suffit de deux quaternions qui décrivent la même orientation avec des signes opposés : q et -q. La tête tourne de 2° autour de y en une image à 90 Hz (dt = 1/90 s) :

| | Avec forçage | Sans forçage |
|---|---|---|
| q1 | 180,0 °/s | 180,0 °/s |
| -q1 (même orientation) | 180,0 °/s | 32 220,0 °/s, dans l'autre sens |

Sans le forçage, le delta de 2° est lu comme 358° dans l'autre sens. Cela donne 89,5 tours par seconde, une valeur absurde. Avec une prédiction, la tête partirait en tournant à l'envers.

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

Vec3 VitesseAngulaire(Quat q0, Quat q1, double dt, bool cheminCourt) {
    Quat d = Mul(q1, Conjugue(q0));
    if (cheminCourt && d.w < 0.0) {
        d = {-d.x, -d.y, -d.z, -d.w};
    }
    Vec3 u = {d.x, d.y, d.z};
    double s = Norme(u);
    if (s < 1e-12) {
        return {0.0, 0.0, 0.0};
    }
    double angle = 2.0 * std::atan2(s, d.w);
    return u * (angle / s / dt);
}

void Cas(const char* nom, Quat q0, Quat q1, double dt) {
    Vec3 avec = VitesseAngulaire(q0, q1, dt, true);
    Vec3 sans = VitesseAngulaire(q0, q1, dt, false);
    std::printf("=== %s ===\n", nom);
    std::printf("avec le forcage : (%.4f, %.4f, %.4f) rad/s, soit %.1f degres/s\n", Net(avec.x),
                Net(avec.y), Net(avec.z), Deg(Norme(avec)));
    std::printf("sans le forcage : (%.4f, %.4f, %.4f) rad/s, soit %.1f degres/s\n", Net(sans.x),
                Net(sans.y), Net(sans.z), Deg(Norme(sans)));
}

int main() {
    double dt = 1.0 / 90.0;
    Quat q0 = {0.0, 0.0, 0.0, 1.0};
    Quat q1 = AxeAngle({0.0, 1.0, 0.0}, Rad(2.0));
    Quat q1Oppose = {-q1.x, -q1.y, -q1.z, -q1.w};
    std::printf("la tete tourne de 2 degres en une image a 90 Hz (dt = %.4f s)\n", dt);
    Cas("q1 du meme signe que q0", q0, q1, dt);
    Cas("q1 de signe oppose (-q1, meme orientation)", q0, q1Oppose, dt);
    return 0;
}
```

## Résultats

```text
la tete tourne de 2 degres en une image a 90 Hz (dt = 0.0111 s)
=== q1 du meme signe que q0 ===
avec le forcage : (0.0000, 3.1416, 0.0000) rad/s, soit 180.0 degres/s
sans le forcage : (0.0000, 3.1416, 0.0000) rad/s, soit 180.0 degres/s
=== q1 de signe oppose (-q1, meme orientation) ===
avec le forcage : (0.0000, 3.1416, 0.0000) rad/s, soit 180.0 degres/s
sans le forcage : (0.0000, -562.3451, 0.0000) rad/s, soit 32220.0 degres/s
```
