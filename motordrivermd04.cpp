#include "motordrivermd04.h"
#include "reglages.h"
#include <QtGlobal>
#include <QtMath>

MotorDriverMD04::MotorDriverMD04()
    : i2c(Reglages::MOTEUR_BUS_I2C, Reglages::MOTEUR_ADRESSE)
{
    i2c.writeRegister(3, qBound(0, Reglages::MOTEUR_ACCELERATION, 255));
    arreter();
}

MotorDriverMD04::~MotorDriverMD04()
{
    arreter();
}

void MotorDriverMD04::setVitesse(double vitesse)
{
    if (Reglages::MOTEUR_INVERSER) vitesse = -vitesse;
    vitesse = qBound(-1.0, vitesse, 1.0);

    int valeur = qRound(qAbs(vitesse) * 243);
    if (valeur == 0) { arreter(); return; }

    i2c.writeRegister(2, valeur);                     // 1. la vitesse
    i2c.writeRegister(0, vitesse > 0 ? 1 : 2);        // 2. puis le sens
}

void MotorDriverMD04::arreter()
{
    i2c.writeRegister(2, 0);
    i2c.writeRegister(0, 0);                          // 0 = arrêt immédiat
}
