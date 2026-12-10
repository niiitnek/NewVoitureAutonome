#include "correcteurpid.h"
#include <QtGlobal>

static const double LIMITE_I = 0.3;   // le terme I seul braque au plus à 30 %

CorrecteurPID::CorrecteurPID(double _consigne, double _kp, double _ki, double _kd, QObject *parent)
    : Correcteur(_consigne, parent), kp(_kp), ki(_ki), kd(_kd)
{
}

void CorrecteurPID::reset()
{
    integrale = 0;
    erreurPrecedente = 0;
    premierAppel = true;
}

double CorrecteurPID::process(double entree)
{
    double erreur = consigne - entree;          // écart entre ce qu'on veut et ce qu'on mesure

    // dt : temps écoulé depuis le dernier calcul, en secondes (une trame lidar ≈ 0,1 s)
    double dt = premierAppel ? 0.1 : chrono.restart() / 1000.0;
    if (premierAppel) { chrono.start(); premierAppel = false; erreurPrecedente = erreur; }
    if (dt <= 0) dt = 0.001;

    // P
    termeP = kp * erreur;

    // I, bornée pour ne pas accumuler à l'infini (« anti-emballement »)
    integrale += erreur * dt;
    // |Ki*intégrale| <= LIMITE_I : le terme I ne peut pas braquer à fond tout seul
    // (sinon un petit déséquilibre gauche/droite qui dure finit en demi-tour)
    if (ki != 0) integrale = qBound(-LIMITE_I / ki, integrale, LIMITE_I / ki);
    termeI = ki * integrale;

    // D
    termeD = kd * (erreur - erreurPrecedente) / dt;
    erreurPrecedente = erreur;

    // Sortie = direction du servo, entre -1 (droite) et +1 (gauche)
    return qBound(-1.0, termeP + termeI + termeD, 1.0);
}
