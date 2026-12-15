#ifndef SUIVRECOULOIR_H
#define SUIVRECOULOIR_H

#include "comportement.h"
#include "correcteurpid.h"
#include <QElapsedTimer>

// Conduite sur piste avec le correcteur PI (validé en test-pid le 10/12) :
//  - DIRECTION : le PI garde la voiture au milieu du couloir
//      mesure = (droite - gauche) / (droite + gauche), consigne 0 ;
//  - VITESSE : selon la place libre droit devant (cône de ±CONE_DEVANT degrés),
//      plus lente en virage, et qui monte doucement (rampe) ;
//  - RECUL : obstacle trop près dans le cône -> marche arrière en braquant
//      pour que le nez parte du côté libre, puis on repart.
// Tous les réglages sont dans reglages.h (partie « Conduite PI »).
class SuivreCouloir : public Comportement
{
    Q_OBJECT
public:
    SuivreCouloir(std::array<int, 360> &distances, double vitesseMax,
                  double kp, double ki, double kd, QObject *parent = nullptr);

    void reinitialiser();               // à l'arrêt (OFF) : PI et rampe repartent de zéro

    // Dernières valeurs calculées, pour l'affichage
    double gauche = 0, droite = 0, devant = 0, vitesse = 0, direction = 0;
    // TFmini ARRIÈRE (mm, -1 = rien), donné avant chaque process(). Utilisé seulement en recul.
    int arriere = -1;
    bool coincee = false;               // obstacle devant ET derrière : arrêt
    QString etat() const { return coincee ? "COINCÉE" : enRecul ? "RECUL" : "avance"; }
    CorrecteurPID pid;

public slots:
    void process() override;

private:
    double moyenne(int de, int a) const;    // distance moyenne entre deux angles voiture
    double vitesseMax;
    bool enRecul = false;
    double coteRecul = 1;
    double directionLissee = 0;         // anti-zigzag (PI_LISSAGE)
    QElapsedTimer chrono;
};

#endif // SUIVRECOULOIR_H
