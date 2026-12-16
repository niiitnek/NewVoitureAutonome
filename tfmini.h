#ifndef TFMINI_H
#define TFMINI_H

// Un mini lidar TFmini-I2C (élément 3b, validé le 10/12).
// Protocole : écrire 01 02 07, lire 8 octets. La réponse arrive décalée d'un octet :
// distance (cm) = octet[2] | octet[3] << 8. Dernier octet = mode (0, 2, 3 ou 7).
class TFmini
{
public:
    TFmini(int bus, int adresse);
    ~TFmini();
    bool estOk() const { return fichier >= 0; }
    // Distance en mm. -1 : rien en vue (plus de 13 m) ou lecture ratée.
    int lire();
    // true si la dernière lecture a eu une réponse valide (même « rien en vue ») : pour l'autotest
    bool aRepondu() const { return repondu; }

private:
    int fichier = -1;
    int adresse;
    bool repondu = false;
};

#endif // TFMINI_H
