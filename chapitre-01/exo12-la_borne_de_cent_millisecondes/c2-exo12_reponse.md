# c2-exo12 : La borne de cent millisecondes

## Réponse

Le mouvement est un aller-retour de la tête : un lacet sinusoïdal d'amplitude 45°, avec une vitesse de pointe de 180°/s. Une vraie tête ne tourne pas indéfiniment à vitesse constante, elle ralentit et revient. La vraie pose est simulée pas à pas (pas de 0,1 ms). L'extrapolation part de t = 0, au moment où la vitesse est maximale, et garde 180°/s.

La dernière colonne donne l'écart, à 1 m de distance, entre le point visé par la tête extrapolée et le point visé par la vraie tête.

```mermaid
xychart-beta
  title "Erreur d'extrapolation, tete a 180 degres/s"
  x-axis "duree (ms)" [10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 150, 200, 250, 300, 350, 400, 450, 500]
  y-axis "erreur (degres)"
  line [0.000, 0.004, 0.013, 0.031, 0.060, 0.103, 0.164, 0.245, 0.348, 0.476, 1.591, 3.719, 7.134, 12.058, 18.655, 27.019, 37.177, 49.082]
```

Jusqu'à 100 ms, l'erreur reste sous un demi-degré (moins de 1 cm à 1 m) : la prédiction aide nettement, puisque sans elle l'erreur serait tout le chemin parcouru, 17,5°. Au-delà, l'erreur croît comme le cube de la durée : 1,6° à 150 ms, 3,7° à 200 ms, 12° à 300 ms. Vers 400 ms, l'extrapolation dit 72° alors que la tête est déjà au bout de sa course (45°) et repart. À 500 ms, elle fait pire que de ne rien prédire : 49° d'erreur, contre 41° si l'on avait gardé la pose de départ. La borne de cent millisecondes se place donc juste avant le coude de la courbe, là où le modèle à vitesse constante commence à mentir plus qu'il n'aide.

## Code

Fichier : [`main.cpp`](main.cpp)

```cpp
#include <cmath>
#include <cstdio>
#include <iostream>
#include <vector>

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

Pose Extrapoler(const Pose& p, Vec3 w, double dt) {
    Pose r = p;
    double vitesse = Norme(w);
    if (vitesse < 1e-12) {
        return r;
    }
    r.orientation = Normaliser(Mul(AxeAngle(w, vitesse * dt), p.orientation));
    return r;
}

double AngleEntre(Quat a, Quat b) {
    double d = std::fabs(a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w);
    return Deg(2.0 * std::acos(std::fmin(1.0, d)));
}

int main() {
    const double VITESSE_MAX = Rad(180.0);
    const double AMPLITUDE = Rad(45.0);
    const double PULSATION = VITESSE_MAX / AMPLITUDE;
    const double PAS = 1e-4;

    Pose tete = {{0.0, 1.6, 0.0}, {0.0, 0.0, 0.0, 1.0}};
    Vec3 w = {0.0, VITESSE_MAX, 0.0};

    std::vector<int> durees;
    for (int ms = 10; ms <= 100; ms += 10) {
        durees.push_back(ms);
    }
    for (int ms = 150; ms <= 1000; ms += 50) {
        durees.push_back(ms);
    }

    double angle = 0.0;
    double vitesse = VITESSE_MAX;
    double t = 0.0;
    std::printf("dt (ms) | vraie (deg) | extrapolee (deg) | erreur (deg) | a 1 m (cm)\n");
    for (int ms : durees) {
        double cible = ms / 1000.0;
        while (t + PAS / 2.0 < cible) {
            vitesse -= PULSATION * PULSATION * angle * PAS;
            angle += vitesse * PAS;
            t += PAS;
        }
        Quat vraie = AxeAngle({0.0, 1.0, 0.0}, angle);
        Pose estimee = Extrapoler(tete, w, cible);
        double erreur = AngleEntre(vraie, estimee.orientation);
        double corde = 2.0 * std::sin(Rad(erreur) / 2.0) * 100.0;
        std::printf("%7d | %11.2f | %16.2f | %12.3f | %10.2f\n", ms, Deg(angle),
                    Deg(VITESSE_MAX * cible), erreur, corde);
    }
    return 0;
}
```

## Résultats

```text
dt (ms) | vraie (deg) | extrapolee (deg) | erreur (deg) | a 1 m (cm)
     10 |        1.80 |             1.80 |        0.000 |       0.00
     20 |        3.60 |             3.60 |        0.004 |       0.01
     30 |        5.39 |             5.40 |        0.013 |       0.02
     40 |        7.17 |             7.20 |        0.031 |       0.05
     50 |        8.94 |             9.00 |        0.060 |       0.10
     60 |       10.70 |            10.80 |        0.103 |       0.18
     70 |       12.44 |            12.60 |        0.164 |       0.29
     80 |       14.16 |            14.40 |        0.245 |       0.43
     90 |       15.85 |            16.20 |        0.348 |       0.61
    100 |       17.52 |            18.00 |        0.476 |       0.83
    150 |       25.41 |            27.00 |        1.591 |       2.78
    200 |       32.28 |            36.00 |        3.719 |       6.49
    250 |       37.87 |            45.00 |        7.134 |      12.44
    300 |       41.94 |            54.00 |       12.058 |      21.01
    350 |       44.35 |            63.00 |       18.655 |      32.42
    400 |       44.98 |            72.00 |       27.019 |      46.72
    450 |       43.82 |            81.00 |       37.177 |      63.75
    500 |       40.92 |            90.00 |       49.082 |      83.07
    550 |       36.38 |            99.00 |       62.618 |     103.93
    600 |       30.40 |           108.00 |       77.604 |     125.33
    650 |       23.20 |           117.00 |       93.802 |     146.04
    700 |       15.07 |           126.00 |      110.926 |     164.75
    750 |        6.35 |           135.00 |      128.650 |     180.25
    800 |       -2.63 |           144.00 |      146.627 |     191.58
    850 |      -11.50 |           153.00 |      164.499 |     198.17
    900 |      -19.91 |           162.00 |      178.087 |     199.97
    950 |      -27.53 |           171.00 |      161.466 |     197.39
   1000 |      -34.06 |           180.00 |      145.944 |     191.23
```
