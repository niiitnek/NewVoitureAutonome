#include "rplidar.h"
#include "reglages.h"
#include <QDebug>
#include <QtMath>
#include <vector>
#include <QDir>
#include <QFileInfo>
#include <QThread>
#include <QStringList>

using namespace sl;

// ---------------------------------------------------------------------
// Recherche automatique du lidar : tous les ports série USB présents,
// à toutes les vitesses des RPLidar. Le premier qui répond est gardé.
//   115200  : A1, A2 (ancien)      256000  : A2M12, A3, S1
//   460800  : C1                   1000000 : S2, S3
// Un lidar qui tourne prouve seulement qu'il est alimenté, pas qu'il parle.
// ---------------------------------------------------------------------
static QStringList portsSerie()
{
    QStringList ports;
    QDir dev("/dev");
    for (const QString &n : dev.entryList({"ttyUSB*", "ttyACM*"}, QDir::System | QDir::Files | QDir::NoDotAndDotDot, QDir::Name)) {
        QFileInfo f("/dev/" + n);
        if (f.isReadable() && f.isWritable()) ports << f.filePath();
        else qWarning().noquote() << "Lidar :" << f.filePath() << "existe mais PAS LE DROIT de l'ouvrir (lancer en root)";
    }
    // Noms "parlants" des adaptateurs USB (Silicon Labs CP210x = RPLidar A1/A2/A3/S1, QinHeng CH340 = C1...)
    QDir parId("/dev/serial/by-id");
    for (const QFileInfo &f : parId.entryInfoList(QDir::System | QDir::Files | QDir::NoDotAndDotDot))
        qInfo().noquote() << "Lidar : adaptateur USB" << f.fileName() << "->" << f.symLinkTarget();
    return ports;
}

static ILidarDriver *chercherLidar(IChannel *&canalTrouve, QString &infos)
{
    const QStringList ports = portsSerie();
    if (ports.isEmpty()) {
        qWarning() << "Lidar : AUCUN port /dev/ttyUSB* ni /dev/ttyACM*."
                   << "Le câble USB de DONNÉES n'est pas branché au Pi (ou le câble ne fait que l'alimentation).";
        return nullptr;
    }
    qInfo().noquote() << "Lidar : ports trouvés :" << ports.join(", ");

    const int vitesses[] = {115200, 256000, 460800, 1000000};
    for (const QString &port : ports) {
        for (int bauds : vitesses) {
            Result<ILidarDriver *> d = createLidarDriver();
            Result<IChannel *> c = createSerialPortChannel(port.toStdString(), bauds);
            if (!d || !c) continue;
            ILidarDriver *drv = *d;
            if (SL_IS_FAIL(drv->connect(*c))) {
                qInfo().noquote() << "Lidar :" << port << "impossible à ouvrir (déjà pris par un autre programme ?)";
                delete drv;
                break;                                  // inutile d'essayer les autres vitesses
            }
            sl_lidar_response_device_info_t info;
            bool ok = SL_IS_OK(drv->getDeviceInfo(info, 600));
            if (!ok) {
                // Un lidar resté en train de mesurer (programme précédent mal arrêté) ne répond pas : on l'arrête
                drv->stop();
                QThread::msleep(100);
                ok = SL_IS_OK(drv->getDeviceInfo(info, 600));
            }
            if (!ok) {
                qInfo().noquote() << "Lidar :" << port << "à" << bauds << "bauds : pas de réponse";
                drv->disconnect();
                delete drv;
                continue;
            }
            QString serie;
            for (int i = 0; i < 16; i++) serie += QString("%1").arg(info.serialnum[i], 2, 16, QChar('0')).toUpper();
            qInfo().noquote() << QString("Lidar TROUVÉ : %1 à %2 bauds, modèle %3 (0x%4), firmware %5.%6, matériel %7, n° %8")
                                 .arg(port).arg(bauds).arg(info.model).arg(info.model, 2, 16, QChar('0'))
                                 .arg(info.firmware_version >> 8).arg(info.firmware_version & 0xFF, 2, 10, QChar('0'))
                                 .arg(info.hardware_version).arg(serie);
            infos = QString("%1 à %2 bauds, firmware %3.%4").arg(port).arg(bauds)
                    .arg(info.firmware_version >> 8).arg(info.firmware_version & 0xFF, 2, 10, QChar('0'));
            sl_lidar_response_device_health_t sante;
            if (SL_IS_OK(drv->getHealth(sante, 600))) {
                qInfo().noquote() << "Lidar : santé"
                                  << (sante.status == SL_LIDAR_STATUS_OK ? "OK" :
                                      sante.status == SL_LIDAR_STATUS_WARNING ? "AVERTISSEMENT" : "ERREUR")
                                  << "code" << sante.error_code;
                if (sante.status != SL_LIDAR_STATUS_OK)
                    infos += QString(", SANTÉ %1 (code %2)")
                             .arg(sante.status == SL_LIDAR_STATUS_WARNING ? "avertissement" : "ERREUR")
                             .arg(sante.error_code);
            }
            canalTrouve = *c;
            return drv;
        }
    }
    qWarning() << "Lidar : AUCUNE réponse, sur aucun port et à aucune vitesse."
               << "Vérifie le câble entre le lidar et sa petite carte USB (nappe), et le câble USB jusqu'au Pi.";
    return nullptr;
}

RpLidar::RpLidar()
{
    drv = chercherLidar(canal, infos);
    if (!drv) return;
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
