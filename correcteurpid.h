#ifndef CORRECTEURPID_H
#define CORRECTEURPID_H

#include "correcteur.h"
#include <QElapsedTimer>

// Correcteur PID : sortie = Kp*erreur + Ki*somme(erreur*dt) + Kd*(variation de l'erreur / dt)
//  - P : corrige proportionnellement à l'écart actuel ;
//  - I : corrige un écart qui dure (la voiture reste décalée d'un côté) ;
//  - D : freine la correction quand l'écart diminue vite (évite que ça oscille).
class CorrecteurPID : public Correcteur
{
    Q_OBJECT
public:
    explicit CorrecteurPID(double _consigne, double _kp, double _ki, double _kd,
                           QObject *parent = nullptr);
    void reset();                       // remet l'intégrale et la mémoire à zéro

    // Les 3 termes du dernier calcul, pour les afficher
    double termeP = 0, termeI = 0, termeD = 0;

public slots:
    double process(double entree) override;

private:
    double kp, ki, kd;
    double integrale = 0;
    double erreurPrecedente = 0;
    bool premierAppel = true;
    QElapsedTimer chrono;               // mesure dt entre deux appels
};

#endif // CORRECTEURPID_H
