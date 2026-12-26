# c2-demo1 : Les deux ordres

## Réponse

L'objet part du point O, posé sur la table, et il pointe vers l'avant. Je fais deux essais, en revenant au point de départ entre les deux.

```text
Tourner puis avancer : R * T

                 position finale
                       ↑
                       │ avancer dans la nouvelle direction
                       │
Départ O  ── rotation ─┘


Avancer puis tourner : T * R

Départ O ───────────► position après déplacement
                           ↻ rotation sur place
                           ↑
                     orientation finale
```

Les deux positions finales ne sont pas au même endroit, alors que l'objet a fait la même rotation et le même déplacement. L'orientation finale, elle, est la même (un quart de tour dans les deux cas). Seule la position change.

Le programme refait les deux essais avec des matrices 4 × 4 : un téléphone à l'origine, qui regarde vers -z, un quart de tour à gauche autour de y, et 20 cm vers l'avant. « Tourner puis avancer » finit à x = -0,20 m : le téléphone a avancé dans sa nouvelle direction. « Avancer puis tourner » finit à z = -0,20 m : il a avancé tout droit, puis tourné sur place. Dans les deux cas, il regarde vers -x.

**Laquelle écrit T * R, laquelle R * T ?** « Tourner puis avancer » s'écrit R * T, et « avancer puis tourner » s'écrit T * R. C'est vérifié dans le programme : `Produit(r, t)` donne la position x = -0,20 m, celle du téléphone qui a tourné avant d'avancer.

Le piège est qu'on peut lire le même produit dans deux sens. Si les mouvements se font dans le repère de l'objet (« j'avance devant moi »), on lit de gauche à droite, dans l'ordre où on les fait : R * T, d'abord tourner, puis avancer devant soi. Si on applique la matrice à un point du monde, on lit de droite à gauche : R * T appliqué à un point le déplace d'abord, puis le fait tourner autour de l'origine du monde. Les deux lectures donnent la même matrice et la même position finale. C'est pour cela que la pose du chapitre, « rotation puis translation » appliquée à un point (p' = R p + t), s'écrit T * R : lue sur les points, c'est R d'abord. Mais lue comme un mouvement de l'objet, c'est « avancer puis tourner sur place ».

**Ce qui m'a trompé :** j'ai d'abord imaginé que les deux opérations conduiraient au même résultat, parce qu'elles contiennent la même rotation et la même translation. Le dessin montre que l'ordre change la trajectoire : dans un cas, l'objet avance après avoir tourné ; dans l'autre, il avance d'abord puis tourne à sa nouvelle position.

## Code

Fichier : [`main.cpp`](main.cpp)

```cpp
#include <cmath>
#include <cstdio>

struct Mat4 {
    double m[4][4];
};

const double PI = 3.14159265358979323846;

Mat4 Produit(const Mat4& a, const Mat4& b) {
    Mat4 r = {};
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            for (int k = 0; k < 4; ++k) {
                r.m[i][j] += a.m[i][k] * b.m[k][j];
            }
        }
    }
    return r;
}

Mat4 Translation(double x, double y, double z) {
    return {{{1, 0, 0, x}, {0, 1, 0, y}, {0, 0, 1, z}, {0, 0, 0, 1}}};
}

Mat4 RotationY(double degres) {
    double a = degres * PI / 180.0;
    double c = std::cos(a);
    double s = std::sin(a);
    return {{{c, 0, s, 0}, {0, 1, 0, 0}, {-s, 0, c, 0}, {0, 0, 0, 1}}};
}

double Net(double v) {
    if (std::fabs(v) < 5e-5) {
        return 0.0;
    }
    return v;
}

void Afficher(const char* nom, const Mat4& m) {
    double avantX = -m.m[0][2];
    double avantZ = -m.m[2][2];
    std::printf("%s\n", nom);
    std::printf("  position finale : x = %.2f m, z = %.2f m\n", Net(m.m[0][3]), Net(m.m[2][3]));
    std::printf("  le telephone regarde vers (%.0f, %.0f) en (x, z)\n", Net(avantX), Net(avantZ));
}

int main() {
    Mat4 r = RotationY(90.0);
    Mat4 t = Translation(0.0, 0.0, -0.20);
    std::printf("depart : x = 0, z = 0, le telephone regarde vers (0, -1)\n");
    Afficher("R * T : je tourne d'un quart de tour a gauche, puis j'avance de 20 cm",
             Produit(r, t));
    Afficher("T * R : j'avance de 20 cm, puis je tourne d'un quart de tour a gauche",
             Produit(t, r));
    return 0;
}
```

## Résultats

```text
depart : x = 0, z = 0, le telephone regarde vers (0, -1)
R * T : je tourne d'un quart de tour a gauche, puis j'avance de 20 cm
  position finale : x = -0.20 m, z = 0.00 m
  le telephone regarde vers (-1, 0) en (x, z)
T * R : j'avance de 20 cm, puis je tourne d'un quart de tour a gauche
  position finale : x = 0.00 m, z = -0.20 m
  le telephone regarde vers (-1, 0) en (x, z)
```
