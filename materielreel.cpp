#include "materielreel.h"
#include "reglages.h"
#include <QDebug>
#include <QtGlobal>

MaterielReel::MaterielReel()
    : servo(Reglages::SERVO_NEUTRE_MS, Reglages::SERVO_AMPLITUDE_MS)
    , tfminiArriere(Reglages::TFMINI_BUS, Reglages::TFMINI_ARRIERE)
    , batterie(Reglages::BATTERIE_BUS, Reglages::BATTERIE_ADRESSE,
               Reglages::BATTERIE_PERIODE_MS, Reglages::BATTERIE_MOYENNE)
    , barre(Reglages::BATTERIE_BUS, Reglages::BARRE_ADRESSE, Reglages::BARRE_LED_ACTIVE_A_HAUT)
{
    // Batterie : envoyée à l'interface (port 1235), contrôlée avant START,
    // et affichée sur le barregraphe (0 LED à 6,0 V, 8 LED à 8,4 V)
    connect(&batterie, &Batterie::nouvelleTension, this, &MaterielReel::majBatterie);
    connect(&batterie, &Batterie::nouvelleTension, this, [this](double volts) {
        double r = qBound(0.0, (volts - Reglages::BARRE_V_VIDE) / (Reglages::BARRE_V_PLEINE - Reglages::BARRE_V_VIDE), 1.0);
        if (barre.estOk()) barre.niveau(qRound(r * 8));
    });
    majBatterie(batterie.tension());
    if (batterie.tension() > 0) emit batterie.nouvelleTension(batterie.tension());   // barregraphe tout de suite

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
    arriere = tfminiArriere.lire();
    qInfo().noquote() << (batterie.tension() > 0
        ? QString("Batterie : %1 V (minimum pour démarrer : %2 V)").arg(batterie.tension(), 0, 'f', 2).arg(Reglages::BATTERIE_MINI, 0, 'f', 1)
        : QString("Batterie : EN ERREUR (rien en 0x49) : START sera refusé"));
    qInfo() << "Barregraphe (0x20)" << (barre.estOk() ? "OK" : "EN ERREUR (la voiture marche quand même)");
    qInfo().noquote() << "TFmini arrière (0x10) :" << (arriere > 0 ? QString::number(arriere) + " mm" : QString("rien en vue ou pas de réponse"));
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
    arriere = tfminiArriere.lire();     // avant newDistances : le comportement a la valeur fraîche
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
