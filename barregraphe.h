#ifndef BARREGRAPHE_H
#define BARREGRAPHE_H

#include "qi2cdevice.h"

// Carte « GEII Troyes 06.2023 » de la voiture : 8 LED + 8 boutons,
// pilotés par un MCP23008 (8 entrées/sorties en I2C), adresse 0x20.
// Registres du MCP23008 utilisés :
//   0x00 IODIR : 1 = entrée, 0 = sortie (au démarrage : tout en entrée)
//   0x0A OLAT  : niveau des sorties (bit 0 = LED 0 ... bit 7 = LED 7)
class Barregraphe
{
public:
    Barregraphe(int bus, unsigned char adresse, bool ledActiveAHaut);
    bool estOk() const { return ok; }
    bool motifBrut(unsigned char octet);   // écrit OLAT tel quel (pour l'essai)
    bool motif(unsigned char leds);        // bit à 1 = LED allumée (tient compte du sens)
    bool niveau(int n);                    // allume les LED 0 à n-1 (n de 0 à 8)
    bool eteindre() { return motif(0); }
    // Autotest : relit IODIR (0x00 attendu = 8 sorties). false = la puce ne répond pas.
    bool relireDirection(unsigned char &valeur) { return puce.readRegister(0x00, valeur); }

private:
    QI2cDevice puce;
    bool actifHaut;
    bool ok = false;
};

#endif // BARREGRAPHE_H
