#include "suivrecouloir.h"
#include "reglages.h"
#include <QtGlobal>

using namespace Reglages;

SuivreCouloir::SuivreCouloir(std::array<int, 360> &distances, double _vitesseMax,
                             double kp, double ki, double kd, QObject *parent)
    : Comportement{distances, parent}
    , pid(0.0, kp, ki, kd, this)
    , vitesseMax(_vitesseMax)
{}

void SuivreCouloir::reinitialiser()
{
    pid.reset();
    enRecul = false;
    vitesse = 0;
    directionLissee = 0;
}

// Moyenne des distances valides entre deux angles voiture (positif = gauche).
// Au-delà de 3 m : compté comme 3 m. Aucun point (côté ouvert) : 3 m aussi.
double SuivreCouloir::moyenne(int de, int a) const
{
    double somme = 0; int n = 0;
    for (int ang = de; ang <= a; ang++) {
        int v = distancesLidar[ang + 180];
        if (v > 0) { somme += qMin(v, 3000); n++; }
    }
    return n > 0 ? somme / n : 3000.0;
}

void SuivreCouloir::process()
{
    // 0. Sécurité : le lidar ne voit presque rien devant -> on s'arrête
    int valides = 0;
    for (int a = -90; a <= 90; a++) if (distancesLidar[a + 180] > 0) valides++;
    if (valides < 30) { reinitialiser(); direction = 0; emit deplacer(0, 0); return; }

    // 1. Mesures
    gauche = moyenne(PI_SECTEUR_DEBUT, PI_SECTEUR_FIN);      // ex. +30° à +90°
    droite = moyenne(-PI_SECTEUR_FIN, -PI_SECTEUR_DEBUT);    // ex. -90° à -30°
    devant = LIDAR_DISTANCE_MAX;                              // obstacle le plus proche dans le cône
    for (int a = -CONE_DEVANT; a <= CONE_DEVANT; a++) {
        int v = distancesLidar[a + 180];
        if (v > 0) devant = qMin(devant, double(v));
    }

    // Obstacle derrière, vu par le TFmini arrière (le RPLidar est aveugle derrière)
    bool bloqueDerriere = arriere > 0 && arriere < TFMINI_ARRET_RECUL;
    coincee = false;

    // 2. Marche arrière en cours
    if (enRecul && bloqueDerriere) {    // on arrête de reculer tout de suite
        enRecul = false;
        pid.reset();
        vitesse = 0;
    }
    if (enRecul) {
        bool fini = (chrono.elapsed() > DUREE_RECUL_MIN_MS && devant > PI_DISTANCE_REPRISE)
                 || chrono.elapsed() > DUREE_RECUL_MAX_MS;
        if (!fini) { vitesse = -VITESSE_RECUL; direction = coteRecul; emit deplacer(vitesse, direction); return; }
        enRecul = false;
        pid.reset();                    // on oublie l'intégrale d'avant le recul
        directionLissee = 0;
        vitesse = 0;                    // la rampe repart de VITESSE_MIN
    }

    // 3. Obstacle trop près droit devant -> marche arrière
    if (devant < PI_DISTANCE_RECUL) {
        if (bloqueDerriere) {           // ni devant ni derrière : on s'arrête, roues vers le côté libre
            coincee = true;
            vitesse = 0; direction = (gauche > droite) ? 1.0 : -1.0;
            emit deplacer(0, direction);
            return;
        }
        enRecul = true;
        // En reculant, braquer à DROITE fait partir le nez à GAUCHE : on braque à l'opposé du côté libre
        coteRecul = (gauche > droite) ? -1.0 : 1.0;
        chrono.start();
        vitesse = -VITESSE_RECUL; direction = coteRecul;
        emit deplacer(vitesse, direction);
        return;
    }

    // 4. Direction : le PI (consigne 0 = milieu du couloir)
    double ecart = (droite - gauche) / (droite + gauche);
    if (qAbs(ecart) < PI_ZONE_MORTE) ecart = 0;               // presque au milieu : on ne corrige pas
    double brute = pid.process(ecart);
    // Lissage : la nouvelle direction ne remplace l'ancienne qu'en partie (évite le zigzag)
    directionLissee = PI_LISSAGE * directionLissee + (1 - PI_LISSAGE) * brute;
    direction = directionLissee;

    // 4b. Anticipation du virage : mur devant qui approche -> on braque vers le côté ouvert
    if (devant < PI_VIRAGE_DISTANCE) {
        double proche = qBound(0.0, (PI_VIRAGE_DISTANCE - devant) / (PI_VIRAGE_DISTANCE - PI_DISTANCE_RECUL), 1.0);
        double cote = (moyenne(20, 60) > moyenne(-60, -20)) ? 1.0 : -1.0;   // +1 = gauche plus ouverte
        direction = qBound(-1.0, direction + cote * PI_VIRAGE_GAIN * proche, 1.0);
    }

    // 5. Vitesse : selon la place devant, freinée en virage, avec rampe à la montée
    double k = qBound(0.0, (devant - PI_DISTANCE_RECUL) / (PI_DISTANCE_LIBRE - PI_DISTANCE_RECUL), 1.0);
    double cible = VITESSE_MIN + (vitesseMax - VITESSE_MIN) * k;
    cible *= 1.0 - PI_FREIN_VIRAGE * qAbs(direction);
    cible = qMax(cible, VITESSE_MIN);                         // en dessous, la voiture ne bouge plus
    double depart = qMax(vitesse, VITESSE_MIN);
    vitesse = qMin(cible, depart + PI_RAMPE);                 // monte doucement, freine tout de suite

    emit deplacer(vitesse, direction);
}
