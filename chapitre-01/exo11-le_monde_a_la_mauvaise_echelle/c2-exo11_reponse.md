# c2-exo11 : Le monde à la mauvaise échelle

## Réponse

Le programme lit un facteur d'échelle et affiche les dimensions de ma salle (celle du plan de c1-exo10) et de son mobilier, multipliées par ce facteur.

Pour que les trois personnes voient la salle et ne lisent pas seulement des nombres, je leur ai montré la même salle, avec les mêmes facteurs, en 3D dans `salle.exe` (c2-demo4). C'est la même séance pour les deux rendus. Chaque personne a vu une seule échelle sans en connaître la valeur : pendant l'essai, les échelles s'appelaient seulement A, B et C. La correspondance (A = 1,4 ; B = 0,7 ; C = 1) ne leur a été donnée qu'après leur réponse. Les tableaux de dimensions plus bas sont ceux de ces trois facteurs.

| Personne | Échelle testée | Facteur réel | Ses mots |
|---|---|---|---|
| Joseph | A | 1,4 | « La pièce paraît vraiment grande. Les objets ont l'air loin, même quand ils sont juste devant moi. » |
| Siméon | C | 1 | « Les proportions me semblent normales. J'arrive à estimer les distances sans trop hésiter. » |
| Kevin | B | 0,7 | « Tout semble petit et rapproché. J'ai l'impression que les meubles sont miniatures. » |

Les réactions suivent le facteur, alors qu'aucune des trois personnes ne le connaissait. L'échelle 1 est la seule qui passe inaperçue : Siméon ne dit rien de la taille, il dit seulement qu'il estime bien les distances. À 0,7, la salle devient une maison de poupée. À 1,4, elle s'agrandit, et Joseph le ressent surtout dans les distances (« même quand ils sont juste devant moi »). Personne n'a parlé de nombres, ni dit « c'est 40 % trop grand » : chacun décrit une sensation. C'est ce que dit le chapitre : une mauvaise échelle ne donne aucune erreur, elle se sent, et c'est le corps qui mesure, avec sa hauteur des yeux et l'écart entre ses yeux comme règle.

## Code

Fichier : [`main.cpp`](main.cpp)

```cpp
#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

struct Objet {
    std::string nom;
    double largeur;
    double profondeur;
    double hauteur;
};

int main() {
    double facteur = 0.0;
    std::cin >> facteur;
    if (!std::cin || facteur <= 0.0) {
        return 1;
    }
    std::vector<Objet> salle = {
        {"salle", 5.00, 4.00, 2.70},
        {"porte", 0.90, 0.05, 2.00},
        {"fenetre", 1.20, 0.05, 1.20},
        {"table", 1.60, 0.80, 0.80},
        {"ordinateur", 0.40, 0.30, 0.25},
    };
    std::printf("facteur : %.2f\n", facteur);
    for (const Objet& o : salle) {
        std::printf("%-10s largeur %.2f m, profondeur %.2f m, hauteur %.2f m\n", o.nom.c_str(),
                    o.largeur * facteur, o.profondeur * facteur, o.hauteur * facteur);
    }
    return 0;
}
```

## Résultats

Entrée : `1.4`

```text
facteur : 1.40
salle      largeur 7.00 m, profondeur 5.60 m, hauteur 3.78 m
porte      largeur 1.26 m, profondeur 0.07 m, hauteur 2.80 m
fenetre    largeur 1.68 m, profondeur 0.07 m, hauteur 1.68 m
table      largeur 2.24 m, profondeur 1.12 m, hauteur 1.12 m
ordinateur largeur 0.56 m, profondeur 0.42 m, hauteur 0.35 m
```

Entrée : `1`

```text
facteur : 1.00
salle      largeur 5.00 m, profondeur 4.00 m, hauteur 2.70 m
porte      largeur 0.90 m, profondeur 0.05 m, hauteur 2.00 m
fenetre    largeur 1.20 m, profondeur 0.05 m, hauteur 1.20 m
table      largeur 1.60 m, profondeur 0.80 m, hauteur 0.80 m
ordinateur largeur 0.40 m, profondeur 0.30 m, hauteur 0.25 m
```

Entrée : `0.7`

```text
facteur : 0.70
salle      largeur 3.50 m, profondeur 2.80 m, hauteur 1.89 m
porte      largeur 0.63 m, profondeur 0.03 m, hauteur 1.40 m
fenetre    largeur 0.84 m, profondeur 0.03 m, hauteur 0.84 m
table      largeur 1.12 m, profondeur 0.56 m, hauteur 0.56 m
ordinateur largeur 0.28 m, profondeur 0.21 m, hauteur 0.17 m
```
