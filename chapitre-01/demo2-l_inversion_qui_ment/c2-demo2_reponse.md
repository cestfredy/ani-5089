# c2-demo2 : L'inversion qui ment

## Réponse

J'ai construit la matrice d'une tête à (0,2 ; 1,6 ; 0,5) m dont la partie rotation est cassée : la première colonne est nulle, et les lignes 2 et 3 de la rotation sont identiques. C'est ce qu'on obtient par exemple quand une étape en amont écrase un axe (une échelle à zéro, ou un quaternion mal converti). Je la passe à mon inversion générale, un Gauss-Jordan avec le garde-fou habituel : si le pivot est nul, elle rend l'identité.

Ce que la fonction m'a répondu : la matrice identité. Aucun message, aucune erreur, et le programme se termine normalement avec le code de retour 0.

**Une. Pourquoi elle n'est pas inversible.** Son déterminant vaut 0 (calculé dans le programme, par développement sur la première ligne). La première colonne est nulle : la matrice envoie l'axe x sur le vecteur nul, donc deux points différents peuvent avoir la même image, et on ne peut plus revenir en arrière. Les lignes 2 et 3 de la rotation, égales, donnent la même chose : un déterminant à deux lignes égales est nul.

**Deux. Ce que verrait l'utilisateur dans le casque.** La matrice de vue devient l'identité. La caméra est donc posée à l'origine de l'espace : en STAGE, c'est le sol, au centre de la zone de jeu, avec le regard vers -z, horizontal. L'utilisateur, qui a les yeux à 1,60 m, se retrouve d'un coup avec les yeux au ras du plancher. Il voit le dessous de la table, et la pièce ne bouge plus du tout quand il tourne la tête, puisque l'identité ne dépend plus de sa pose. Cela dure tant que la pose en amont reste fausse. Si c'est une seule image, c'est un éclair de 11 à 14 ms (une image à 90 ou 72 Hz), qu'il ressentira comme un saut sans pouvoir dire ce qu'il a vu. Si la cause reste (une pose jamais initialisée par exemple), c'est permanent : un monde figé collé aux yeux, exactement le conflit entre l'oreille interne et la vue qui rend malade en quelques secondes.

Ce bug est plus grave qu'un plantage. Un programme qui s'arrête donne une pile d'appels, une ligne et un message : on sait où chercher. Celui-ci ne donne rien. L'image sort à l'heure, les journaux sont vides, et la seule trace est une sensation chez la personne qui porte le casque. On va chercher dans le rendu, dans les nuanceurs ou dans le suivi, partout sauf dans l'inversion qui a « réussi ».

**Pour qu'il parle.** D'abord, je n'inverse pas une pose avec l'inversion générale : je l'écris à la main (conjugué du quaternion, position opposée tournée), ce qui n'a pas de cas singulier. Ensuite, je vérifie en amont ce qui peut casser : la norme du quaternion doit être proche de 1, sinon c'est une erreur. Et si j'ai quand même besoin d'une inversion générale, elle doit rendre un échec plutôt qu'une matrice : c'est la fonction `InverseQuiParle` du programme. Elle calcule le déterminant, écrit un message sur la sortie d'erreur avec le numéro de l'image, rend `false`, et l'appelant garde la vue précédente au lieu d'afficher une vue fausse. En version de mise au point, j'ajouterais un `assert` pour que le programme s'arrête net sur la ligne fautive.

## Code

Fichier : [`main.cpp`](main.cpp)

```cpp
#include <cmath>
#include <cstdio>
#include <utility>

struct Mat4 {
    double m[4][4];
};

Mat4 Identite() {
    return {{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}}};
}

Mat4 InverseGenerale(Mat4 a) {
    Mat4 inv = Identite();
    for (int c = 0; c < 4; ++c) {
        int pivot = c;
        for (int r = c + 1; r < 4; ++r) {
            if (std::fabs(a.m[r][c]) > std::fabs(a.m[pivot][c])) {
                pivot = r;
            }
        }
        if (std::fabs(a.m[pivot][c]) < 1e-12) {
            return Identite();
        }
        for (int k = 0; k < 4; ++k) {
            std::swap(a.m[c][k], a.m[pivot][k]);
            std::swap(inv.m[c][k], inv.m[pivot][k]);
        }
        double d = a.m[c][c];
        for (int k = 0; k < 4; ++k) {
            a.m[c][k] /= d;
            inv.m[c][k] /= d;
        }
        for (int r = 0; r < 4; ++r) {
            if (r == c) {
                continue;
            }
            double f = a.m[r][c];
            for (int k = 0; k < 4; ++k) {
                a.m[r][k] -= f * a.m[c][k];
                inv.m[r][k] -= f * inv.m[c][k];
            }
        }
    }
    return inv;
}

double Det3(double a, double b, double c, double d, double e, double f, double g, double h,
            double i) {
    return a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g);
}

double Determinant(const Mat4& a) {
    double total = 0.0;
    double signe = 1.0;
    for (int c = 0; c < 4; ++c) {
        double mineur[9];
        int n = 0;
        for (int r = 1; r < 4; ++r) {
            for (int k = 0; k < 4; ++k) {
                if (k != c) {
                    mineur[n] = a.m[r][k];
                    n += 1;
                }
            }
        }
        double d = Det3(mineur[0], mineur[1], mineur[2], mineur[3], mineur[4], mineur[5],
                        mineur[6], mineur[7], mineur[8]);
        total += signe * a.m[0][c] * d;
        signe = -signe;
    }
    return total;
}

bool InverseQuiParle(const Mat4& a, Mat4& sortie, int image) {
    double d = Determinant(a);
    if (std::fabs(d) < 1e-9) {
        std::fprintf(stderr, "image %d : matrice de la tete non inversible (det = %g), "
                             "je garde la vue precedente\n", image, d);
        return false;
    }
    sortie = InverseGenerale(a);
    return true;
}

void Afficher(const char* titre, const Mat4& a) {
    std::printf("%s\n", titre);
    for (int i = 0; i < 4; ++i) {
        std::printf("  [%7.3f %7.3f %7.3f %7.3f]\n", a.m[i][0] + 0.0, a.m[i][1] + 0.0,
                    a.m[i][2] + 0.0, a.m[i][3] + 0.0);
    }
}

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    Mat4 tete = {{{0.0, 0.0, 1.0, 0.2}, {0.0, 1.0, 0.0, 1.6}, {0.0, 1.0, 0.0, 0.5},
                  {0.0, 0.0, 0.0, 1.0}}};
    Afficher("matrice de la tete (degeneree) :", tete);
    std::printf("determinant : %.6f\n", Determinant(tete));
    Mat4 vue = InverseGenerale(tete);
    Afficher("ce que rend l'inversion generale :", vue);
    Mat4 precedente = Identite();
    if (!InverseQuiParle(tete, precedente, 1234)) {
        std::printf("la version qui parle a refuse la matrice\n");
    }
    std::printf("fin du programme, code de retour 0\n");
    return 0;
}
```

## Résultats

```text
matrice de la tete (degeneree) :
  [  0.000   0.000   1.000   0.200]
  [  0.000   1.000   0.000   1.600]
  [  0.000   1.000   0.000   0.500]
  [  0.000   0.000   0.000   1.000]
determinant : 0.000000
ce que rend l'inversion generale :
  [  1.000   0.000   0.000   0.000]
  [  0.000   1.000   0.000   0.000]
  [  0.000   0.000   1.000   0.000]
  [  0.000   0.000   0.000   1.000]
image 1234 : matrice de la tete non inversible (det = 0), je garde la vue precedente
la version qui parle a refuse la matrice
fin du programme, code de retour 0
```
