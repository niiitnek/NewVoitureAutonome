#ifndef RPLIDAR_H
#define RPLIDAR_H

#include <array>
#include <QString>
#include "sl_lidar_driver.h"

// RPLidar cherché automatiquement (ttyUSB*/ttyACM*, 115200 à 1000000 bauds). lire() remplit le tableau avec la convention
// du programme : case 180 = devant, 270 = gauche, 90 = droite, 0 = derrière.
// 0 = pas de mesure.
class RpLidar
{
public:
    RpLidar();
    ~RpLidar();

    bool estOk() const { return drv != nullptr; }
    // Lit un tour complet (environ 100 ms). Renvoie le nombre de mesures valides.
    int lire(std::array<int, 360> &distances);
    // Port, vitesse, firmware et santé trouvés au démarrage (pour l'autotest)
    QString description() const { return infos; }

private:
    sl::ILidarDriver *drv = nullptr;
    sl::IChannel *canal = nullptr;
    QString infos;
};

#endif // RPLIDAR_H
