#ifndef MATERIELREEL_H
#define MATERIELREEL_H

#include "materiel.h"
#include "motordrivermd04.h"
#include "servomoteur.h"
#include "rplidar.h"
#include "tfmini.h"
#include "batterie.h"
#include "barregraphe.h"
#include <QTimer>
#include <QElapsedTimer>

// Le corps de la voiture réelle. S'utilise exactement comme MaterielSimule :
// newDistances() quand le lidar a fait un tour, deplacer(vitesse, direction).
// Conventions identiques au simulateur : direction > 0 = gauche, vitesse > 0 = avant.
class MaterielReel : public Materiel
{
    Q_OBJECT
public:
    MaterielReel();
    ~MaterielReel() override;

    bool estOk() const;
    void autoriser(bool m) { marche = m; }   // pour les modes de test uniquement
    void arretUrgence();
    QString etatServo() const { return servo.etat(); }
    // TFmini ARRIÈRE (0x10), lu à chaque tour de lidar : mm, -1 = rien en vue
    int distanceArriere() const { return arriere; }

    // Autotest de chaque composant (fait au démarrage, et sur "AUTOTEST" reçu sur le port 1236).
    // Ne fait PAS tourner le moteur ni braquer les roues : la voiture peut être au sol.
    QStringList autotest() override;

public slots:
    void deplacer(double vitesse, double direction) override;

private slots:
    void lireLidar();
    void surveiller();

private:
    ServoMoteur servo;
    MotorDriverMD04 moteur;
    RpLidar lidar;
    TFmini tfminiArriere;
    Batterie batterie;
    Barregraphe barre;
    int arriere = -1;
    QTimer timerLidar, timerSurveillance;
    QElapsedTimer depuisDerniereTrame;
    double vitesseActuelle = 0;
};

#endif // MATERIELREEL_H
