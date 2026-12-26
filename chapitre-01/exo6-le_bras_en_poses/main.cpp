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

const double BRAS = 0.30;
const double AVANT_BRAS = 0.25;

Pose Composer(const Pose& parent, const Pose& enfant) {
    Vec3 position = Appliquer(parent, enfant.position);
    Quat orientation = Normaliser(Mul(parent.orientation, enfant.orientation));
    return {position, orientation};
}

int main() {
    Pose coudeLocal = {{BRAS, 0.0, 0.0}, AxeAngle({0.0, 1.0, 0.0}, Rad(90.0))};
    Pose mainLocale = {{AVANT_BRAS, 0.0, 0.0}, {0.0, 0.0, 0.0, 1.0}};
    const double angles[] = {0.0, 45.0, 90.0, 180.0};

    for (double angle : angles) {
        Pose epaule = {{0.0, 0.0, 0.0}, AxeAngle({0.0, 1.0, 0.0}, Rad(angle))};
        Pose coude = Composer(epaule, coudeLocal);
        Pose main = Composer(coude, mainLocale);
        std::printf("epaule tournee de %.0f degres\n", angle);
        AfficherVec("  coude dans le monde : ", coude.position);
        AfficherVec("  main dans le monde : ", main.position);
        std::printf("  distance epaule-main : %.4f m\n", Norme(main.position));
    }

    Pose repos = {{0.0, 0.0, 0.0}, {0.0, 0.0, 0.0, 1.0}};
    Vec3 mainAuRepos = Composer(Composer(repos, coudeLocal), mainLocale).position;
    double pire = 0.0;
    for (int a = 0; a < 360; ++a) {
        Pose epaule = {{0.0, 0.0, 0.0}, AxeAngle({0.0, 1.0, 0.0}, Rad(a))};
        Vec3 main = Composer(Composer(epaule, coudeLocal), mainLocale).position;
        Vec3 attendue = Tourner(epaule.orientation, mainAuRepos);
        pire = std::fmax(pire, Norme(main - attendue));
    }
    std::printf("sur 360 angles, ecart max entre la main et la main tournee : %.3e m\n", pire);
    return 0;
}
