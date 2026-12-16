#ifndef MOTORDRIVERMD04_H
#define MOTORDRIVERMD04_H

#include "qi2cdevice.h"

// Driver moteur MD04 (I2C 0x58).
// Registres : 0 = commande (1 avant, 2 arrière, 0 arrêt immédiat),
//             2 = vitesse (0 à 243), 3 = accélération (0 rapide ... 255 lent).
// La notice demande d'écrire la vitesse AVANT la commande
// (l'an dernier c'était l'inverse : la vitesse n'était prise qu'au coup suivant).
class MotorDriverMD04
{
public:
    MotorDriverMD04();
    ~MotorDriverMD04();               // arrête le moteur à la fermeture du programme

    bool estOk() const { return i2c.estOuvert(); }
    void setVitesse(double vitesse);  // -1 (arrière) ... +1 (avant)
    void arreter();                   // arrêt immédiat
    // Autotest : relit un registre (7 = version du logiciel du MD04). false = ne répond pas.
    bool lireRegistre(unsigned char registre, unsigned char &valeur) { return i2c.readRegister(registre, valeur); }

private:
    QI2cDevice i2c;
};

#endif // MOTORDRIVERMD04_H
