#include <cmath>
#include <cstdio>
#include <cstring>

struct Quat {
    double x;
    double y;
    double z;
    double w;
};

const double PI = 3.14159265358979323846;

Quat Mul(Quat a, Quat b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
            a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
            a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}

Quat Conjugue(Quat q) {
    return {-q.x, -q.y, -q.z, q.w};
}

Quat Lacet(double degres) {
    double a = degres * PI / 180.0;
    return {0.0, std::sin(a / 2.0), 0.0, std::cos(a / 2.0)};
}

double VitesseLacet(Quat q0, Quat q1, double dt, bool cheminCourt) {
    Quat d = Mul(q1, Conjugue(q0));
    if (cheminCourt && d.w < 0.0) {
        d = {-d.x, -d.y, -d.z, -d.w};
    }
    double s = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    if (s < 1e-12) {
        return 0.0;
    }
    double angle = 2.0 * std::atan2(s, d.w);
    return d.y / s * angle / dt * 180.0 / PI;
}

int main(int argc, char** argv) {
    bool cheminCourt = argc > 1 && std::strcmp(argv[1], "court") == 0;
    double dt = 1.0 / 90.0;
    double vitesse = 45.0;
    std::printf("chemin court force : %s\n", cheminCourt ? "oui" : "non");
    Quat precedent = Lacet(0.0);
    for (int image = 1; image <= 8; ++image) {
        double lacet = vitesse * image * dt;
        Quat capteur = Lacet(lacet);
        if (image >= 5) {
            capteur = {-capteur.x, -capteur.y, -capteur.z, -capteur.w};
        }
        double w = VitesseLacet(precedent, capteur, dt, cheminCourt);
        std::printf("image %d : lacet %.2f deg, q.w du capteur %+.4f, vitesse %9.1f deg/s\n",
                    image, lacet, capteur.w, w);
        precedent = capteur;
    }
    return 0;
}
