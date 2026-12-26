# c2-demo3 : Le tour complet à l'envers

## Réponse

Une tête tourne lentement, à 45°/s, et le programme calcule sa vitesse angulaire à chaque image à 90 Hz, à partir de deux orientations successives. Entre deux images, la tête tourne donc de 0,5° : c'est un delta minuscule.

À partir de l'image 5, le capteur rend le quaternion avec le signe opposé (q.w passe de +0,9998 à -0,9998). C'est la même orientation, puisque q et -q décrivent la même rotation, et cela arrive vraiment, par exemple quand on convertit une matrice en quaternion ou quand le quaternion vient d'une autre bibliothèque.

**Sans le forçage** (`main.exe`), l'image 5 donne -32 355°/s : le delta de 0,5° est lu comme un tour de 359,5° dans l'autre sens. Une prédiction qui utiliserait cette vitesse ferait partir la tête de presque 90 tours par seconde à l'envers pendant une image. Les images 6 à 8 redeviennent justes, parce que les deux quaternions ont de nouveau le même signe : le défaut n'apparaît qu'à l'instant du changement de signe, ce qui le rend difficile à attraper.

**Avec les trois lignes** (`main.exe court`), toutes les images donnent 45,0°/s, y compris l'image 5. Les trois lignes sont celles-ci, dans `VitesseLacet` :

```cpp
    if (cheminCourt && d.w < 0.0) {
        d = {-d.x, -d.y, -d.z, -d.w};
    }
```

Si la partie réelle du delta est négative, l'angle dépasse 180° : je prends -d, qui est la même rotation par le petit côté. Dans le programme, elles sont activées par l'argument `court`, pour montrer les deux versions avec le même code.

## Code

Fichier : [`main.cpp`](main.cpp)

```cpp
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
```

## Résultats

Sans le forçage (`main.exe`) :

```text
chemin court force : non
image 1 : lacet 0.50 deg, q.w du capteur +1.0000, vitesse      45.0 deg/s
image 2 : lacet 1.00 deg, q.w du capteur +1.0000, vitesse      45.0 deg/s
image 3 : lacet 1.50 deg, q.w du capteur +0.9999, vitesse      45.0 deg/s
image 4 : lacet 2.00 deg, q.w du capteur +0.9998, vitesse      45.0 deg/s
image 5 : lacet 2.50 deg, q.w du capteur -0.9998, vitesse  -32355.0 deg/s
image 6 : lacet 3.00 deg, q.w du capteur -0.9997, vitesse      45.0 deg/s
image 7 : lacet 3.50 deg, q.w du capteur -0.9995, vitesse      45.0 deg/s
image 8 : lacet 4.00 deg, q.w du capteur -0.9994, vitesse      45.0 deg/s
```

Avec les trois lignes (`main.exe court`) :

```text
chemin court force : oui
image 1 : lacet 0.50 deg, q.w du capteur +1.0000, vitesse      45.0 deg/s
image 2 : lacet 1.00 deg, q.w du capteur +1.0000, vitesse      45.0 deg/s
image 3 : lacet 1.50 deg, q.w du capteur +0.9999, vitesse      45.0 deg/s
image 4 : lacet 2.00 deg, q.w du capteur +0.9998, vitesse      45.0 deg/s
image 5 : lacet 2.50 deg, q.w du capteur -0.9998, vitesse      45.0 deg/s
image 6 : lacet 3.00 deg, q.w du capteur -0.9997, vitesse      45.0 deg/s
image 7 : lacet 3.50 deg, q.w du capteur -0.9995, vitesse      45.0 deg/s
image 8 : lacet 4.00 deg, q.w du capteur -0.9994, vitesse      45.0 deg/s
```
