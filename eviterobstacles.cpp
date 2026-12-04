#include "eviterobstacles.h"
#include "reglages.h"
#include <QtMath>
#include <QtGlobal>

using namespace Reglages;

EviterObstacles::EviterObstacles(std::array<int, 360> &distances, QObject *parent)
    : Comportement{distances, parent}
{}

// Place libre (mm) si la voiture partait selon "cap" (degrés, positif à gauche) :
// distance du premier point qui tombe dans le couloir de la voiture.
double EviterObstacles::placeLibre(int cap) const
{
    double libre = LIDAR_DISTANCE_MAX;
    for (int a = -100; a <= 100; a++) {
        int d = distancesLidar[a + 180];
        if (d <= 0) continue;
        double ecart = qDegreesToRadians(double(a - cap));
        double devant = d * qCos(ecart);
        if (devant > 0 && qAbs(d * qSin(ecart)) < DEMI_LARGEUR_COULOIR)
            libre = qMin(libre, devant);
    }
    return libre;
}

// Plus petite distance dans un secteur de 50° derrière.
// Avec la zone aveugle arrière (reglages.h), il n'y a plus de mesure ici :
// renvoie LIDAR_DISTANCE_MAX, et seule DUREE_RECUL_MAX_MS limite le recul.
double EviterObstacles::placeDerriere() const
{
    double mini = LIDAR_DISTANCE_MAX;
    for (int a = -25; a <= 25; a++) {
        int d = distancesLidar[(a + 360) % 360];
        if (d > 0) mini = qMin(mini, double(d));
    }
    return mini;
}

void EviterObstacles::process()
{
    // 0. Sécurité : si le lidar ne voit presque rien devant, on ne devine pas, on s'arrête
    int valides = 0;
    for (int a = -90; a <= 90; a++) if (distancesLidar[a + 180] > 0) valides++;
    if (valides < 30) { enRecul = false; emit deplacer(0, 0); return; }

    // 1. Meilleur cap : beaucoup de place, et pas trop loin de "tout droit"
    int meilleurCap = 0;
    double meilleurScore = -1e9;
    for (int cap = -60; cap <= 60; cap += 2) {
        double score = qMin(placeLibre(cap), DISTANCE_LIBRE) - PENALITE_VIRAGE * qAbs(cap);
        if (score > meilleurScore) { meilleurScore = score; meilleurCap = cap; }
    }
    double devant = placeLibre(0);
    double versCap = placeLibre(meilleurCap);

    // 2. Marche arrière
    if (enRecul) {
        // On ne repart que si l'axe n'est plus bouché ET qu'il y a de la place quelque part
        bool assezDePlace = devant > DISTANCE_COLLE
                         && (devant > DISTANCE_REPRISE || versCap > DISTANCE_REPRISE);
        bool bloqueDerriere = placeDerriere() < DISTANCE_ARRIERE;
        bool tropLong = dureeRecul.elapsed() > DUREE_RECUL_MAX_MS;
        if (assezDePlace || bloqueDerriere || tropLong) {
            enRecul = false;
            if (bloqueDerriere && !assezDePlace) { emit deplacer(0, 0); return; }
        } else {
            emit deplacer(-VITESSE_RECUL, coteRecul);
            return;
        }
    }
    // Recul : plus de place vers le meilleur cap, ou obstacle collé dans l'axe
    if (versCap < DISTANCE_RECUL || devant < DISTANCE_COLLE) {
        if (placeDerriere() < DISTANCE_ARRIERE) { emit deplacer(0, 0); return; }  // coincée
        enRecul = true;
        // En reculant, on braque à l'opposé du côté où l'on veut repartir
        coteRecul = (placeLibre(45) > placeLibre(-45)) ? -1 : 1;
        dureeRecul.start();
        emit deplacer(-VITESSE_RECUL, coteRecul);
        return;
    }

    // 3. Direction vers le meilleur cap, lissée pour éviter que le servo tremble
    double direction = qBound(-1.0, double(meilleurCap) / ANGLE_BRAQUAGE_MAX, 1.0);
    directionLissee = LISSAGE_DIRECTION * directionLissee + (1 - LISSAGE_DIRECTION) * direction;

    // 4. Vitesse selon la place devant
    double k = qBound(0.0, (qMin(devant, versCap) - DISTANCE_RECUL) / (DISTANCE_LIBRE - DISTANCE_RECUL), 1.0);
    emit deplacer(VITESSE_MIN + (VITESSE_MAX - VITESSE_MIN) * k, directionLissee);
}
