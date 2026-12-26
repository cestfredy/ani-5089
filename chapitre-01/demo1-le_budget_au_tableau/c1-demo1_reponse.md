# c1-demo1 : Le budget au tableau

## Réponse

**Premier jet, de mémoire, avant toute recherche :**

| Étape | Mon estimation |
|---|:---:|
| Capteurs | 5 ms |
| Transmission | 5 ms |
| Application | 10 ms |
| Compositeur | 5 ms |
| Écran | 15 ms |
| **Total** | **40 ms** |

Mon premier jet fait le double du budget : à lui seul, il dirait qu'aucun casque ne peut tenir 20 ms. Je donnais surtout beaucoup trop à l'écran (15 ms), parce que je pensais au temps de réponse d'un écran LCD ordinaire. Les capteurs et la transmission étaient aussi surestimés.

**Corrigé avec les sources** (celles de c1-exo2) :

| Étape | Valeur retenue | Source |
|---|:---:|---|
| Capteurs | 2 ms | Oculus, [Building a Sensor for Low Latency VR](https://www.meta.com/blog/building-a-sensor-for-low-latency-vr/) : environ 2 ms entre le mouvement et la réception par le moteur |
| Transmission | 1 ms | J. Carmack, [Latency Mitigation Strategies](https://danluu.com/latency-mitigation/) : 1 ms pour un périphérique scruté à 1000 Hz (8 ms à 125 Hz, celui d'un périphérique ordinaire) |
| Compositeur | 1,5 ms | Valeur mesurée introuvable : je garde le milieu de l'intervalle du chapitre (1 à 2 ms) |
| Écran | 2 ms | A. Vlachos (Valve), [Advanced VR Rendering](https://media.steampowered.com/apps/valve/2015/Alex_Vlachos_Advanced_VR_Rendering_GDC2015.pdf) : environ 2 ms d'affichage sur le HTC Vive (écran OLED) |
| Application | ce qui reste | voir plus bas |

![Le budget de vingt millisecondes, de mémoire puis corrigé](budget.png)

**Combien reste-t-il pour mon code ?** 20 - (2 + 1 + 1,5 + 2) = 13,5 ms en théorie. Mais mon code ne peut pas dépasser une image : à 90 Hz, l'image suivante doit partir au bout de 11,1 ms. Il me reste donc au plus 11 ms environ, et plutôt une dizaine en pratique, dans l'intervalle de 5 à 11 ms du chapitre. Si le capteur est scruté à 125 Hz au lieu de 1000 Hz, la transmission prend 8 ms au lieu de 1, et il ne reste plus que 6,5 ms.

**Moyenne ou plafond ?** C'est un plafond, à tenir à chaque image : si mon code tient le budget dix-neuf images sur vingt, il rate une échéance toutes les vingt images, soit quatre ou cinq fois par seconde à 90 Hz, et chacune de ces images est remplacée par la précédente déformée, ce qui se voit comme une saccade et se sent.

Pour ma boucle, cela change la façon de mesurer et d'écrire. Je mesure la pire image, pas la moyenne. Je garde une marge sous les 11 ms. Et je ne mets dans la boucle rien dont la durée n'est pas bornée : pas de chargement de fichier, pas d'allocation, pas d'attente d'un autre fil. Le chargement part dans un fil séparé, et la boucle prend ce qui est prêt.
