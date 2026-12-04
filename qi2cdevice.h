#ifndef QI2CDEVICE_H
#define QI2CDEVICE_H

#include <QObject>

// Accès à un composant I2C par /dev/i2c-N.
// Contrairement à la version de l'an dernier, ne lance pas d'exception :
// si le composant est absent, estOuvert() renvoie false et un message s'affiche.
class QI2cDevice : public QObject
{
    Q_OBJECT
public:
    QI2cDevice(int bus, unsigned char adresse, QObject *parent = nullptr);
    ~QI2cDevice() override;

    bool estOuvert() const { return fichier >= 0; }
    bool writeRegister(unsigned char registre, unsigned char valeur);
    bool readRegister(unsigned char registre, unsigned char &valeur);
    bool readBytes(unsigned char *data, int nombre);   // lecture directe, sans registre

private:
    int fichier = -1;
    unsigned char adresse;
};

#endif // QI2CDEVICE_H
