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

QString EviterObstacles::etat() const
{
    return etatActuel == Recul ? "RECUL" : etatActuel == Degagement ? "degagement" : "avance";
}

void EviterObstacles::process()
{
    // 0. Sécurité : si le lidar ne voit presque rien devant, on ne devine pas, on s'arrête
    int valides = 0;
    for (int a = -90; a <= 90; a++) if (distancesLidar[a + 180] > 0) valides++;
    if (valides < 30) { etatActuel = Avance; emit deplacer(0, 0); return; }

    // 1. Meilleur cap : beaucoup de place, et pas trop loin de "tout droit"
    int meilleurCap = 0;
    double meilleurScore = -1e9;
    for (int cap = -60; cap <= 60; cap += 2) {
        double score = qMin(placeLibre(cap), DISTANCE_LIBRE) - PENALITE_VIRAGE * qAbs(cap);
        if (score > meilleurScore) { meilleurScore = score; meilleurCap = cap; }
    }
    double devant = placeLibre(0);
    double versCap = placeLibre(meilleurCap);

    // 2. Marche arrière en cours : elle dure AU MOINS DUREE_RECUL_MIN_MS
    if (etatActuel == Recul) {
        bool assezDePlace = devant > DISTANCE_COLLE
                         && (devant > DISTANCE_REPRISE || versCap > DISTANCE_REPRISE);
        bool bloqueDerriere = placeDerriere() < DISTANCE_ARRIERE;
        bool fini = (chrono.elapsed() > DUREE_RECUL_MIN_MS && assezDePlace)
                 || chrono.elapsed() > DUREE_RECUL_MAX_MS;
        if (bloqueDerriere) { etatActuel = Avance; emit deplacer(0, 0); return; }
        if (!fini) { emit deplacer(-VITESSE_RECUL, coteRecul); return; }
        // Fin du recul : on repart en braquant à fond de l'autre côté
        etatActuel = Degagement;
        chrono.start();
        directionLissee = -coteRecul;
    }

    // 3. Dégagement : avance lente, braquage à fond côté libre, on ne change pas d'avis
    if (etatActuel == Degagement) {
        if (devant < DISTANCE_COLLE) {               // toujours collée : on recule encore
            etatActuel = Recul;
            chrono.start();
            emit deplacer(-VITESSE_RECUL, coteRecul);
            return;
        }
        if (chrono.elapsed() < DUREE_DEGAGEMENT_MS) {
            emit deplacer(VITESSE_MIN, -coteRecul);
            return;
        }
        etatActuel = Avance;
    }

    // 4. Faut-il reculer ? Plus de place vers aucun cap, ou obstacle collé dans l'axe
    if (versCap < DISTANCE_RECUL || devant < DISTANCE_COLLE) {
        if (placeDerriere() < DISTANCE_ARRIERE) { emit deplacer(0, 0); return; }  // coincée
        etatActuel = Recul;
        // En reculant, on braque à l'opposé du côté où l'on veut repartir
        coteRecul = (placeLibre(45) > placeLibre(-45)) ? -1 : 1;
        chrono.start();
        emit deplacer(-VITESSE_RECUL, coteRecul);
        return;
    }

    // 5. Direction vers le meilleur cap, lissée pour éviter que le servo tremble
    double direction = qBound(-1.0, double(meilleurCap) / ANGLE_BRAQUAGE_MAX, 1.0);
    directionLissee = LISSAGE_DIRECTION * directionLissee + (1 - LISSAGE_DIRECTION) * direction;

    // 6. Vitesse selon la place devant
    double k = qBound(0.0, (qMin(devant, versCap) - DISTANCE_RECUL) / (DISTANCE_LIBRE - DISTANCE_RECUL), 1.0);
    emit deplacer(VITESSE_MIN + (VITESSE_MAX - VITESSE_MIN) * k, directionLissee);
}
