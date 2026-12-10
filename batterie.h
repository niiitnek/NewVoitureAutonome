#ifndef BATTERIE_H
#define BATTERIE_H

#include <QObject>
#include <QTimer>
#include <QList>
#include "qi2cdevice.h"

// Tension de la batterie, lue par le MCP3021 (CAN 10 bits) en I2C 0x49.
// Même calcul que le programme du collègue d'Enzo :
//   tension = brut / 1023 * 3,3 V * (10k + 18k) / 10k
// La valeur annoncée est la MOYENNE des dernières lectures : un creux bref
// (démarrage du moteur) ne compte pas comme une batterie faible.
class Batterie : public QObject
{
    Q_OBJECT
public:
    Batterie(int bus, unsigned char adresse, int periodeMs, int nombreMoyenne);
    double lireInstantanee();                    // une lecture, en volts (-1 si échec)
    double tension() const { return moyenne; }   // dernière moyenne, -1 si inconnue
    double derniere() const { return instant; }  // dernière lecture seule

signals:
    void nouvelleTension(double volts);          // à chaque mesure réussie

private slots:
    void mesurer();

private:
    QI2cDevice adc;
    QTimer timer;
    QList<double> dernieres;
    int nombre;
    double moyenne = -1, instant = -1;
};

#endif // BATTERIE_H
