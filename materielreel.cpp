#include "materielreel.h"
#include "reglages.h"
#include <QDebug>
#include <QtGlobal>

MaterielReel::MaterielReel()
    : servo(Reglages::SERVO_NEUTRE_MS, Reglages::SERVO_AMPLITUDE_MS)
{
    // Lecture du lidar en continu : lire() attend la fin d'un tour (~100 ms)
    connect(&timerLidar, &QTimer::timeout, this, &MaterielReel::lireLidar);
    timerLidar.start(0);

    // Chien de garde : si le lidar se tait, on arrête
    connect(&timerSurveillance, &QTimer::timeout, this, &MaterielReel::surveiller);
    timerSurveillance.start(50);
    depuisDerniereTrame.start();

    qInfo() << "Servo" << (servo.estOk() ? "OK" : "EN ERREUR") << servo.chemin();
    qInfo() << "Moteur" << (moteur.estOk() ? "OK" : "EN ERREUR (i2cdetect -y 1 doit montrer 58)");
    qInfo() << "Lidar" << (lidar.estOk() ? "OK" : "EN ERREUR");
}

MaterielReel::~MaterielReel()
{
    arretUrgence();
}

bool MaterielReel::estOk() const
{
    return servo.estOk() && moteur.estOk() && lidar.estOk();
}

void MaterielReel::arretUrgence()
{
    moteur.arreter();
    servo.setPosition(0);
    vitesseActuelle = 0;
}

void MaterielReel::deplacer(double vitesse, double direction)
{
    // Même règle que MaterielSimule : sans START, on ne roule pas
    if (!marche) vitesse = 0;
    vitesse   = qBound(-Reglages::VITESSE_PLAFOND, vitesse, Reglages::VITESSE_PLAFOND);
    direction = qBound(-1.0, direction, 1.0);

    // Passage direct avant <-> arrière : on marque l'arrêt une fois
    if (vitesse * vitesseActuelle < 0) moteur.arreter();

    moteur.setVitesse(vitesse);
    servo.setPosition(direction);
    vitesseActuelle = vitesse;
    emit newState(vitesse, direction);
}

void MaterielReel::lireLidar()
{
    if (!lidar.estOk()) { timerLidar.stop(); return; }
    // Moins de 60 mesures sur un tour : trame inutilisable, on l'ignore
    if (lidar.lire(distanceLidar) < 60) return;
    depuisDerniereTrame.restart();
    emit newDistances();
}

void MaterielReel::surveiller()
{
    if (vitesseActuelle != 0 && depuisDerniereTrame.elapsed() > Reglages::CHIEN_DE_GARDE_MS) {
        qWarning() << "Plus de lidar depuis" << depuisDerniereTrame.elapsed() << "ms : arrêt";
        arretUrgence();
        emit newState(0, 0);
    }
}
