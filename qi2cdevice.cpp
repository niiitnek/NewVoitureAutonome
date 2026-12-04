#include "qi2cdevice.h"
#include <QDebug>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>

QI2cDevice::QI2cDevice(int bus, unsigned char _adresse, QObject *parent)
    : QObject(parent), adresse(_adresse)
{
    QByteArray nom = "/dev/i2c-" + QByteArray::number(bus);
    fichier = ::open(nom.constData(), O_RDWR);
    if (fichier < 0) {
        qWarning() << "I2C : impossible d'ouvrir" << nom;
        return;
    }
    if (::ioctl(fichier, I2C_SLAVE, adresse) < 0) {
        qWarning() << "I2C : adresse" << Qt::hex << adresse << "refusée";
        ::close(fichier);
        fichier = -1;
    }
}

QI2cDevice::~QI2cDevice()
{
    if (fichier >= 0) ::close(fichier);
}

bool QI2cDevice::writeRegister(unsigned char registre, unsigned char valeur)
{
    if (fichier < 0) return false;
    unsigned char buffer[2] = {registre, valeur};
    if (::write(fichier, buffer, 2) != 2) {
        qWarning() << "I2C" << Qt::hex << adresse << ": échec écriture registre" << registre;
        return false;
    }
    return true;
}

bool QI2cDevice::readRegister(unsigned char registre, unsigned char &valeur)
{
    if (fichier < 0) return false;
    if (::write(fichier, &registre, 1) != 1) return false;
    return ::read(fichier, &valeur, 1) == 1;
}

bool QI2cDevice::readBytes(unsigned char *data, int nombre)
{
    if (fichier < 0) return false;
    return ::read(fichier, data, nombre) == nombre;
}
