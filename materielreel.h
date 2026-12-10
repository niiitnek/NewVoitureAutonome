#ifndef MATERIELREEL_H
#define MATERIELREEL_H

#include "materiel.h"
#include "motordrivermd04.h"
#include "servomoteur.h"
#include "rplidar.h"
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

public slots:
    void deplacer(double vitesse, double direction) override;

private slots:
    void lireLidar();
    void surveiller();

private:
    ServoMoteur servo;
    MotorDriverMD04 moteur;
    RpLidar lidar;
    QTimer timerLidar, timerSurveillance;
    QElapsedTimer depuisDerniereTrame;
    double vitesseActuelle = 0;
};

#endif // MATERIELREEL_H
