#include "rplidar.h"
#include "reglages.h"
#include <QDebug>
#include <QtMath>
#include <vector>

using namespace sl;

RpLidar::RpLidar()
{
    Result<ILidarDriver *> d = createLidarDriver();
    Result<IChannel *> c = createSerialPortChannel("/dev/ttyUSB0", 115200);
    if (!d || !c) { qWarning() << "Lidar : création du driver impossible"; return; }
    drv = *d;
    canal = *c;

    sl_lidar_response_device_info_t info;
    if (SL_IS_FAIL(drv->connect(canal)) || SL_IS_FAIL(drv->getDeviceInfo(info))) {
        qWarning() << "Lidar : pas de réponse sur /dev/ttyUSB0 (branché ? droits ?)";
        delete drv;
        drv = nullptr;
        return;
    }
    qInfo() << "Lidar connecté, firmware" << (info.firmware_version >> 8)
            << "." << (info.firmware_version & 0xFF);
    drv->setMotorSpeed();
    drv->startScan(false, true);
}

RpLidar::~RpLidar()
{
    if (drv) {
        drv->stop();
        drv->setMotorSpeed(0);
        delete drv;
    }
}

int RpLidar::lire(std::array<int, 360> &distances)
{
    if (!drv) return 0;

    static std::vector<sl_lidar_response_measurement_node_hq_t> noeuds(8192);
    size_t nombre = noeuds.size();
    // Délai max 500 ms : si le lidar se tait, on rend la main (le chien de garde arrête la voiture)
    if (SL_IS_FAIL(drv->grabScanDataHq(noeuds.data(), nombre, 500))) return 0;

    std::array<int, 360> brut{};
    for (size_t i = 0; i < nombre; i++) {
        int d = qRound(noeuds[i].dist_mm_q2 / 4.0);
        if (d < Reglages::LIDAR_DISTANCE_MIN) continue;   // pas de mesure, ou la voiture elle-même
        // Angle du capteur (0..360, sens horaire) -> angle voiture (positif à gauche)
        int a = qRound(noeuds[i].angle_z_q14 * 90.0 / 16384.0);
        if (Reglages::LIDAR_INVERSER) a = -a;
        a += Reglages::LIDAR_DECALAGE;
        int indice = (((a + 180) % 360) + 360) % 360;
        // Plusieurs mesures dans le même degré : on garde la plus proche (prudent)
        if (brut[indice] == 0 || d < brut[indice]) brut[indice] = d;
    }

    // Trous : on prend le plus proche des voisins à moins de 3°
    int valides = 0;
    for (int i = 0; i < 360; i++) {
        int d = brut[i];
        if (d == 0) {
            for (int j = -3; j <= 3; j++) {
                int v = brut[(i + j + 360) % 360];
                if (v > 0 && (d == 0 || v < d)) d = v;
            }
        }
        // Zone aveugle arrière : angle voiture = i - 180, on ne garde que |angle| <= LIDAR_ANGLE_VISIBLE
        if (qAbs(i - 180) > Reglages::LIDAR_ANGLE_VISIBLE) d = 0;
        distances[i] = d;
        if (d > 0) valides++;
    }
    return valides;
}
