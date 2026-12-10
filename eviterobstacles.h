#ifndef EVITEROBSTACLES_H
#define EVITEROBSTACLES_H

#include "comportement.h"
#include <QElapsedTimer>

// Comportement pour la voiture réelle (objectifs 1 et 3 de la partie 2) :
//  - pour chaque cap entre -60° et +60°, calcule la place libre dans un couloir
//    de la largeur de la voiture ;
//  - va vers le cap le plus dégagé (en préférant tout droit) ;
//  - ralentit quand ça se rapproche ;
//  - recule en braquant à l'opposé quand il n'y a plus la place.
// Tous les réglages sont dans reglages.h.
class EviterObstacles : public Comportement
{
    Q_OBJECT
public:
    explicit EviterObstacles(std::array<int, 360> &distances, QObject *parent = nullptr);

    double placeLibre(int cap) const;    // mm libres droit devant selon ce cap
    double placeDerriere() const;
    QString etat() const;                // "avance", "RECUL" ou "degagement" (pour test-decision)

public slots:
    void process() override;

private:
    enum Etat { Avance, Recul, Degagement };
    Etat etatActuel = Avance;
    int coteRecul = 1;                   // braquage pendant le recul (le dégagement braque à l'opposé)
    double directionLissee = 0;
    QElapsedTimer chrono;                // durée du recul ou du dégagement en cours
};

#endif // EVITEROBSTACLES_H
