#include "manche.h"

#include <cstdio>

const float ZONE_MORTE = 0.15f;
const float VITESSE_MAXIMALE = 2.5f;
const float VALEURS[6] = {0.f, 0.08f, 0.15f, 0.30f, 0.60f, 1.00f};

int main() {
    std::printf("manche  seuillee (m/s)  retiree (m/s)\n");
    for (float manche : VALEURS) {
        float seuillee = VitesseSeuillee(manche, ZONE_MORTE, VITESSE_MAXIMALE);
        float retiree = VitesseRetiree(manche, ZONE_MORTE, VITESSE_MAXIMALE);
        std::printf("%6.2f  %14.3f  %13.3f\n", manche, seuillee, retiree);
    }
    return 0;
}
