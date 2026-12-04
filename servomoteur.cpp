#include "servomoteur.h"
#include "reglages.h"
#include <QFile>
#include <QDir>
#include <QThread>
#include <QDebug>
#include <QtGlobal>

static const qint64 PERIODE_NS = 20000000;   // 20 ms

// Cherche un pwmchip qui possède le canal voulu (sur le Pi 5 : celui du RP1, 4 canaux).
int ServoMoteur::chercherPwmChip()
{
    if (Reglages::SERVO_PWMCHIP >= 0) return Reglages::SERVO_PWMCHIP;
    QDir pwm("/sys/class/pwm");
    const QStringList chips = pwm.entryList({"pwmchip*"}, QDir::Dirs | QDir::System, QDir::Name);
    for (const QString &c : chips) {
        QFile f(pwm.filePath(c + "/npwm"));
        if (f.open(QIODevice::ReadOnly) && f.readAll().trimmed().toInt() > Reglages::SERVO_CANAL) {
            qInfo() << "Servo : utilise" << c;
            return c.mid(7).toInt();
        }
    }
    return 0;
}

ServoMoteur::ServoMoteur(double offset_ms, double amp_ms)
    : offset(offset_ms), amp(amp_ms)
{
    const int chip = chercherPwmChip();
    const QString base = QString("/sys/class/pwm/pwmchip%1").arg(chip);
    dossier = QString("%1/pwm%2").arg(base).arg(Reglages::SERVO_CANAL);

    // 1. Faire apparaître le canal (s'il n'existe pas déjà)
    if (!QDir(dossier).exists()) {
        QFile exp(base + "/export");
        if (exp.open(QIODevice::WriteOnly)) {
            exp.write(QByteArray::number(Reglages::SERVO_CANAL));
            exp.close();
        }
        // Le noyau met un peu de temps à créer les fichiers et leurs droits
        for (int i = 0; i < 20 && !QFile::exists(dossier + "/period"); i++) QThread::msleep(10);
        QThread::msleep(50);
    }

    // 2. Période, puis neutre, puis activation (duty_cycle doit rester < period)
    ok = ecrire("period", PERIODE_NS);
    setPosition(0);
    ok = ecrire("enable", 1) && ok;

    if (!ok) qWarning() << "Servo : échec sur" << dossier
                        << "(dtoverlay=pwm-2chan dans /boot/firmware/config.txt ? droits ?)";
}

ServoMoteur::~ServoMoteur()
{
    setPosition(0);
}

void ServoMoteur::setPosition(double position)
{
    if (Reglages::SERVO_INVERSER) position = -position;
    position = qBound(-1.0, position, 1.0);
    // ENTIER en nanosecondes : sysfs refuse "1.5e+06"
    qint64 duty = qRound64((offset + position * amp) * 1000000.0);
    ecrire("duty_cycle", duty);
}

bool ServoMoteur::ecrire(const QString &fichier, qint64 valeur)
{
    QFile f(dossier + "/" + fichier);
    if (!f.open(QIODevice::WriteOnly)) {
        qWarning() << "Servo : impossible d'ouvrir" << f.fileName();
        return false;
    }
    bool reussi = f.write(QByteArray::number(valeur)) > 0;
    f.close();               // c'est à la fermeture que le noyau valide la valeur
    return reussi && f.error() == QFile::NoError;
}
