#pragma once

#include <cmath>

inline float VitesseSeuillee(float manche, float zone, float maximum) {
    float absolue = std::fabs(manche);
    if (absolue < zone) {
        return 0.f;
    }
    float vitesse = maximum * absolue;
    return manche < 0.f ? -vitesse : vitesse;
}

inline float VitesseRetiree(float manche, float zone, float maximum) {
    float absolue = std::fabs(manche);
    if (absolue < zone) {
        return 0.f;
    }
    float utile = 1.f;
    if (zone < 1.f) {
        utile = (absolue - zone) / (1.f - zone);
    }
    if (utile > 1.f) {
        utile = 1.f;
    }
    float vitesse = maximum * utile;
    return manche < 0.f ? -vitesse : vitesse;
}
