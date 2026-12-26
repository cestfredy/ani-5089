# c2-exo1 : Les trois directions

## Réponse

La convention du module est celle d'OpenXR : repère main droite, +x vers la droite, +y vers le haut, et l'avant vers les z négatifs. Les trois fonctions l'écrivent une fois pour toutes :

- `Avant()` rend (0, 0, -1) ;
- `Haut()` rend (0, 1, 0) ;
- `Droite()` rend (1, 0, 0).

Le repère est bien direct : `Droite()` × `Haut()` = (0, 0, 1), c'est-à-dire l'opposé de `Avant()`.

Le programme lit un point x y z et affiche, dans l'ordre, son produit scalaire avec `Avant()`, `Haut()` et `Droite()`. Le deuxième essai montre le piège : le point (0, 0, -3) est à 3 m devant moi, et son produit avec `Avant()` vaut bien +3. Si j'avais écrit l'avant en +z, j'aurais obtenu -3 sans aucune erreur.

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

Vec3 Avant() {
    return {0.0, 0.0, -1.0};
}

Vec3 Haut() {
    return {0.0, 1.0, 0.0};
}

Vec3 Droite() {
    return {1.0, 0.0, 0.0};
}

double Scalaire(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

double Net(double v) {
    if (std::fabs(v) < 5e-5) {
        return 0.0;
    }
    return v;
}

int main() {
    Vec3 p;
    std::cin >> p.x >> p.y >> p.z;
    if (!std::cin) {
        return 1;
    }
    std::printf("%.4f\n", Net(Scalaire(p, Avant())));
    std::printf("%.4f\n", Net(Scalaire(p, Haut())));
    std::printf("%.4f\n", Net(Scalaire(p, Droite())));
    return 0;
}
```

## Résultats

Entrée : `1.5 -2 0.25`

```text
-0.2500
-2.0000
1.5000
```

Entrée : `0 0 -3`

```text
3.0000
0.0000
0.0000
```
