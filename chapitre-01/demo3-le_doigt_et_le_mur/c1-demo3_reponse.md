# c1-demo3 : Le doigt et le mur

## Réponse

Chaque personne tend un doigt, fixe le mur du fond, ferme un œil puis l'autre, et estime de combien le doigt saute par rapport au mur. Elle recommence avec le doigt (un repère tenu) à trois mètres.

| Personne | Saut à 30 cm | Saut à 3 m | Rapport |
|---|:---:|:---:|:---:|
| Joseph | 18 cm | 2 cm | 9 |
| Siméon | 12 cm | 1 cm | 12 |
| Kevin | 25 cm | 3 cm | 8 |

Les trois estimations ne sont pas les mêmes, puisque ce sont des estimations à l'œil. Mais pour chacun, le saut est environ dix fois plus grand à 30 cm qu'à 3 m.

**Pourquoi faudra-t-il dessiner deux fois ?** Parce que chaque œil voit la scène depuis un endroit différent, à 6,5 cm l'un de l'autre, et donc ne voit pas la même image : le doigt n'est pas devant le même point du mur pour l'œil gauche et pour l'œil droit. C'est cette différence entre les deux images qui donne le relief. Un écran unique montre la même image aux deux yeux, donc aucun décalage, donc pas de profondeur. Dans un casque, il faut calculer une image pour chaque œil, depuis la position de chaque œil.

**Même écart, saut différent : comment est-ce possible ?** Sur le dessin, je tire les lignes de vue de chaque œil à travers le doigt jusqu'au mur.

![Lignes de vue, doigt proche et doigt loin](lignes_de_vue.png)

Les deux lignes partent de deux points séparés de 6,5 cm et se croisent au doigt. Ce qui compte n'est pas l'écart entre les yeux, mais l'angle sous lequel on voit cet écart depuis le doigt : environ 6,5 cm divisé par la distance. À 30 cm, l'angle vaut 6,5 / 30 ≈ 0,22 rad, soit environ 12°. À 3 m, il vaut 6,5 / 300 ≈ 0,022 rad, soit environ 1,2°. Il est dix fois plus petit, et c'est bien le rapport d'environ 10 que les trois personnes ont estimé. Quand le doigt est proche, les lignes de vue s'ouvrent beaucoup derrière lui et touchent le mur loin l'une de l'autre. Quand il est loin, elles restent presque parallèles.

Le saut diminue donc comme l'inverse de la distance. C'est pour cela que le relief est très fort pour ce qu'on a sous la main et presque nul au-delà de quelques mètres. C'est aussi pour cela qu'un écart entre les yeux faux se remarque surtout sur les objets proches, et que le rendu des deux yeux doit placer chaque caméra exactement à la position de son œil.
