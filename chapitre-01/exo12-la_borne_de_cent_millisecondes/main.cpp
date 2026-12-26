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
