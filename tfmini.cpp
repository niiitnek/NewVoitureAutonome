#include "tfmini.h"
#include <QDebug>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>

TFmini::TFmini(int bus, int _adresse) : adresse(_adresse)
{
    QByteArray nom = "/dev/i2c-" + QByteArray::number(bus);
    fichier = ::open(nom.constData(), O_RDWR);
    if (fichier < 0) qWarning() << "TFmini : impossible d'ouvrir" << nom;
}

TFmini::~TFmini()
{
    if (fichier >= 0) ::close(fichier);
}

int TFmini::lire()
{
    repondu = false;
    if (fichier < 0) return -1;
    unsigned char cmd[3] = {0x01, 0x02, 0x07}, rep[8] = {0};
    i2c_msg msgs[2] = {{(__u16)adresse, 0, 3, cmd}, {(__u16)adresse, I2C_M_RD, 8, rep}};
    i2c_rdwr_ioctl_data d = {msgs, 2};
    if (::ioctl(fichier, I2C_RDWR, &d) < 0) return -1;
    int mode = rep[7];
    if (mode != 0x00 && mode != 0x02 && mode != 0x03 && mode != 0x07) return -1;
    repondu = true;
    int cm = rep[2] | (rep[3] << 8);
    if (cm <= 0 || cm >= 1300) return -1;      // rien dans sa portée
    return cm * 10;
}
