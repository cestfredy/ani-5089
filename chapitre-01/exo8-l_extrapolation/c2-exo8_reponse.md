# c2-exo8 : L'extrapolation

## Réponse

La fonction avance une pose de dt secondes à vitesses constantes. La position avance de v·dt. L'orientation tourne d'un angle |w|·dt autour de l'axe w / |w|, et ce petit quaternion est multiplié à gauche, parce que la vitesse angulaire est donnée dans le repère du monde.

Le seul endroit où l'on divise est le calcul de l'axe (w / |w|). Si la vitesse angulaire est nulle (moins de 10⁻¹² rad/s), la fonction garde l'orientation telle quelle et ne divise pas.

Entrée : `px py pz qx qy qz qw vx vy vz wx wy wz dt`, v en m/s, w en rad/s, dt en secondes.

- Essai 1 : tête à 1,6 m, 0,5 m/s vers la droite et 1 m/s vers l'avant, 180°/s autour de y, pendant 50 ms. Elle avance de (0,025 ; 0 ; -0,05) et tourne de 9° : w = cos(4,5°) = 0,9969.
- Essai 2 : même chose avec une vitesse angulaire nulle. L'orientation reste (0, 0, 0, 1), sans division par zéro.
- Essai 3 : tête déjà tournée de 45° autour de y, qui hoche de 90°/s autour de x pendant 20 ms (1,8°).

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

Pose Extrapoler(const Pose& p, Vec3 v, Vec3 w, double dt) {
    Pose r;
    r.position = p.position + v * dt;
    double vitesse = Norme(w);
    if (vitesse < 1e-12) {
        r.orientation = p.orientation;
        return r;
    }
    Quat delta = AxeAngle(w, vitesse * dt);
    r.orientation = Normaliser(Mul(delta, p.orientation));
    return r;
}

int main() {
    Pose p;
    Vec3 v;
    Vec3 w;
    double dt = 0.0;
    bool lu = LirePose(p) && LireVec(v) && LireVec(w);
    std::cin >> dt;
    if (!lu || !std::cin) {
        return 1;
    }
    Pose r = Extrapoler(p, v, w, dt);
    std::printf("%.4f %.4f %.4f %.4f %.4f %.4f %.4f\n", Net(r.position.x), Net(r.position.y),
                Net(r.position.z), Net(r.orientation.x), Net(r.orientation.y),
                Net(r.orientation.z), Net(r.orientation.w));
    return 0;
}
```

## Résultats

Entrée : `0 1.6 0 0 0 0 1 0.5 0 -1 0 3.1415927 0 0.05`

```text
0.0250 1.6000 -0.0500 0.0000 0.0785 0.0000 0.9969
```

Entrée : `0 1.6 0 0 0 0 1 0.5 0 -1 0 0 0 0.05`

```text
0.0250 1.6000 -0.0500 0.0000 0.0000 0.0000 1.0000
```

Entrée : `0.1 1.7 -0.2 0 0.3826834 0 0.9238795 0 0 0 1.5707963 0 0 0.02`

```text
0.1000 1.7000 -0.2000 0.0145 0.3826 0.0060 0.9238
```
