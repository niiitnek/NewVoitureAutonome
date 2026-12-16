#include "materielreel.h"
#include "reglages.h"
#include <QDebug>
#include <QtGlobal>
#include <QThread>
#include <QDateTime>
#include <QRegularExpression>
#include <QNetworkInterface>
#include <QMap>

MaterielReel::MaterielReel()
    : servo(Reglages::SERVO_NEUTRE_MS, Reglages::SERVO_AMPLITUDE_MS)
    , tfminiArriere(Reglages::TFMINI_BUS, Reglages::TFMINI_ARRIERE)
    , batterie(Reglages::BATTERIE_BUS, Reglages::BATTERIE_ADRESSE,
               Reglages::BATTERIE_PERIODE_MS, Reglages::BATTERIE_MOYENNE)
    , barre(Reglages::BATTERIE_BUS, Reglages::BARRE_ADRESSE, Reglages::BARRE_LED_ACTIVE_A_HAUT)
{
    // Batterie : envoyée à l'interface (port 1235), contrôlée avant START,
    // et affichée sur le barregraphe (0 LED à 6,0 V, 8 LED à 8,4 V)
    connect(&batterie, &Batterie::nouvelleTension, this, &MaterielReel::majBatterie);
    connect(&batterie, &Batterie::nouvelleTension, this, [this](double volts) {
        double r = qBound(0.0, (volts - Reglages::BARRE_V_VIDE) / (Reglages::BARRE_V_PLEINE - Reglages::BARRE_V_VIDE), 1.0);
        if (barre.estOk()) barre.niveau(qRound(r * 8));
    });
    majBatterie(batterie.tension());
    if (batterie.tension() > 0) emit batterie.nouvelleTension(batterie.tension());   // barregraphe tout de suite

    // Lecture du lidar en continu : lire() attend la fin d'un tour (~100 ms)
    connect(&timerLidar, &QTimer::timeout, this, &MaterielReel::lireLidar);
    timerLidar.start(0);

    // Chien de garde : si le lidar se tait, on arrête
    connect(&timerSurveillance, &QTimer::timeout, this, &MaterielReel::surveiller);
    timerSurveillance.start(50);
    depuisDerniereTrame.start();

    // Autotest de tous les composants : affiché dans la sortie de l'application
    // et envoyé à l'interface sur le port 1236
    publierAutotest(autotest());
    arriere = tfminiArriere.lire();
}

// ---------------------------------------------------------------------
//  POIDS D'IMPORTANCE de chaque composant (choix d'Enzo, 16/12) :
//    BLOQUANT : rouge, et START refusé tant que la panne est là
//    MINEUR   : orange, la voiture démarre quand même
//    INFO     : rouge, la voiture démarre quand même
//  Pour changer l'importance d'un composant, il suffit de changer son poids ici.
// ---------------------------------------------------------------------
enum Poids { INFO = 1, MINEUR = 2, BLOQUANT = 3 };
static const QMap<QString, Poids> POIDS = {
    {"Lidar",               BLOQUANT},
    {"Moteur MD04",         BLOQUANT},
    {"Servo",               BLOQUANT},
    {"Batterie",            BLOQUANT},   // illisible OU sous BATTERIE_MINI
    {"TFmini arrière",      MINEUR},
    {"TFmini gauche",       MINEUR},
    {"TFmini avant gauche", MINEUR},
    {"TFmini avant droit",  MINEUR},
    {"TFmini droite",       MINEUR},
    {"Barregraphe",         INFO},
    {"Réseau",              INFO},
};

// ---------------------------------------------------------------------
//  AUTOTEST : chaque composant est vraiment interrogé (pas seulement « le fichier s'ouvre »).
//  Une ligne par composant : "NOM|ETAT|détail", ETAT = OK, ATTENTION ou ECHEC.
//  Composants INDISPENSABLES pour rouler : lidar, moteur, servo, batterie.
// ---------------------------------------------------------------------
QStringList MaterielReel::autotest()
{
    QStringList lignes;
    QStringList critiquesEnEchec, mineures;
    int nbOk = 0;
    // etat = "OK", ou "ECHEC" / "ATTENTION" proposé par le test. Le POIDS du composant décide
    // de la couleur finale et du blocage du démarrage.
    auto ajouter = [&](const QString &nom, QString etat, const QString &detail) {
        const Poids poids = POIDS.value(nom, INFO);
        if (etat == "OK") nbOk++;
        else if (poids == MINEUR) { etat = "ATTENTION"; mineures << nom; }      // orange, démarre
        else if (poids == BLOQUANT && etat == "ECHEC") critiquesEnEchec << nom; // rouge, START refusé
        else mineures << nom;                                                   // INFO : rouge, démarre
        lignes << nom + "|" + etat + "|" + detail;
    };

    // 1. Lidar : il doit renvoyer un tour complet de mesures
    if (!lidar.estOk())
        ajouter("Lidar", "ECHEC", "introuvable sur les ports USB (câble USB, nappe, ou changer de port USB sur le Pi)");
    else {
        int points = 0;
        for (int essai = 0; essai < 6 && points < 60; essai++) points = lidar.lire(distanceLidar);   // 3 s au plus
        if (points < 60)
            ajouter("Lidar", "ECHEC", QString("répond (%1) mais ne renvoie pas de tour complet (%2 points) : moteur du lidar ?")
                    .arg(lidar.description()).arg(points));
        else
            ajouter("Lidar", "OK", QString("%1 points, devant %2 | %3").arg(points)
                    .arg(distanceLidar[180] > 0 ? QString::number(distanceLidar[180]) + " mm" : QString("rien"))
                    .arg(lidar.description()));
    }

    // 2. Moteur MD04 : on relit son registre 7 (version de son logiciel), sans le faire tourner
    unsigned char version = 0;
    if (moteur.lireRegistre(7, version))
        ajouter("Moteur MD04", "OK", QString("répond en 0x%1 (version logiciel %2)")
                .arg(Reglages::MOTEUR_ADRESSE, 2, 16, QChar('0')).arg(version));
    else
        ajouter("Moteur MD04", "ECHEC", QString("ne répond pas en 0x%1 : alimentation de puissance, interrupteur, câble I2C ?")
                .arg(Reglages::MOTEUR_ADRESSE, 2, 16, QChar('0')));

    // 3. Servo : la PWM doit être activée et au neutre (relu dans sysfs).
    //    Ça prouve que le signal sort du Pi, pas que le servo est branché (voir test-servo).
    const QString etatPwm = servo.etat();
    const QRegularExpressionMatch duty = QRegularExpression("duty_cycle=(\\d+)").match(etatPwm);
    const qint64 attendu = qRound64(Reglages::SERVO_NEUTRE_MS * 1000000.0);
    if (!servo.estOk())
        ajouter("Servo", "ECHEC", "PWM impossible à régler sur " + servo.chemin() + " (dtoverlay=pwm-2chan dans config.txt ?)");
    else if (!etatPwm.contains("enable=1") || !duty.hasMatch()
             || qAbs(duty.captured(1).toLongLong() - attendu) > Reglages::SERVO_ZONE_MORTE_NS)
        ajouter("Servo", "ECHEC", "PWM pas au neutre ou pas activée " + etatPwm);
    else
        ajouter("Servo", "OK", QString("PWM active au neutre (%1 ms) sur %2").arg(Reglages::SERVO_NEUTRE_MS).arg(servo.chemin()));

    // 4. Batterie (MCP3021) : une lecture directe
    const double v = batterie.lireInstantanee();
    if (v < 0)
        ajouter("Batterie", "ECHEC", QString("rien en 0x%1 : START sera refusé").arg(Reglages::BATTERIE_ADRESSE, 2, 16, QChar('0')));
    else if (v < Reglages::BATTERIE_MINI)
        ajouter("Batterie", "ECHEC", QString("%1 V, sous le minimum de %2 V : START sera refusé, recharge-la")
                .arg(v, 0, 'f', 2).arg(Reglages::BATTERIE_MINI, 0, 'f', 1));
    else if (v > 9.0)
        ajouter("Batterie", "ATTENTION", QString("%1 V : valeur incohérente (plus de 9 V), vérifier le calcul").arg(v, 0, 'f', 2));
    else
        ajouter("Batterie", "OK", QString("%1 V (minimum %2 V)").arg(v, 0, 'f', 2).arg(Reglages::BATTERIE_MINI, 0, 'f', 1));

    // 5. Barregraphe (MCP23008) : on relit sa configuration, puis toutes les LED 0,4 s (contrôle à l'œil)
    unsigned char iodir = 0xFF;
    if (!barre.estOk() || !barre.relireDirection(iodir))
        ajouter("Barregraphe", "ECHEC", QString("ne répond pas en 0x%1 (la voiture peut rouler quand même)")
                .arg(Reglages::BARRE_ADRESSE, 2, 16, QChar('0')));
    else if (iodir != 0x00)
        ajouter("Barregraphe", "ECHEC", QString("répond mais sorties mal configurées (IODIR = 0x%1)").arg(iodir, 2, 16, QChar('0')));
    else {
        barre.niveau(8);
        QThread::msleep(400);
        const double t = batterie.tension();
        barre.niveau(t > 0 ? qRound(qBound(0.0, (t - Reglages::BARRE_V_VIDE) / (Reglages::BARRE_V_PLEINE - Reglages::BARRE_V_VIDE), 1.0) * 8) : 0);
        ajouter("Barregraphe", "OK", "répond, les 8 LED se sont allumées 0,4 s");
    }

    // 6. Les 5 TFmini : chacun doit répondre (« rien en vue » compte comme une réponse)
    struct Capteur { const char *nom; int adresse; };
    const Capteur capteurs[] = {
        {"TFmini arrière",      Reglages::TFMINI_ARRIERE},
        {"TFmini gauche",       Reglages::TFMINI_GAUCHE},
        {"TFmini avant gauche", Reglages::TFMINI_AVANT_GAUCHE},
        {"TFmini avant droit",  Reglages::TFMINI_AVANT_DROIT},
        {"TFmini droite",       Reglages::TFMINI_DROITE},
    };
    for (const Capteur &c : capteurs) {
        TFmini tf(Reglages::TFMINI_BUS, c.adresse);
        const int mm = tf.lire();
        const QString adr = QString("0x%1").arg(c.adresse, 2, 16, QChar('0'));
        if (!tf.aRepondu())
            ajouter(c.nom, "ECHEC",
                    "ne répond pas en " + adr + (c.adresse == Reglages::TFMINI_ARRIERE
                        ? QString(" : les reculs ne seront pas surveillés") : QString(" (pas utilisé par « rouler »)")));
        else
            ajouter(c.nom, "OK", adr + " : " + (mm > 0 ? QString::number(mm) + " mm" : QString("répond, rien en vue")));
    }

    // 7. Réseau : les 4 ports de l'interface
    QStringList ips;
    for (const QHostAddress &ip : QNetworkInterface::allAddresses())
        if (ip.protocol() == QAbstractSocket::IPv4Protocol && !ip.isLoopback()) ips << ip.toString();
    if (!supervisionOk())
        ajouter("Réseau", "ECHEC", "un port (4321, 1234, 1235 ou 1236) n'a pas pu s'ouvrir : un autre programme tourne encore ?");
    else if (ips.isEmpty())
        ajouter("Réseau", "ATTENTION", "ports ouverts mais aucune adresse IP (wifi / câble ?)");
    else
        ajouter("Réseau", "OK", "ports 4321, 1234, 1235, 1236 ouverts, IP " + ips.join(" "));

    // Bilan. Les pannes majeures bloquent START (voir Materiel::recevoirSupervision).
    pannesBloquantes = critiquesEnEchec;
    const int total = lignes.size();
    lignes.prepend(QString("DEBUT|%1|%2").arg(total).arg(QDateTime::currentDateTime().toString("dd/MM HH:mm:ss")));
    if (critiquesEnEchec.isEmpty())
        lignes << QString("BILAN|OK|%1 sur %2 OK : la voiture peut rouler%3").arg(nbOk).arg(total)
                  .arg(mineures.isEmpty() ? QString() : " (pannes non bloquantes : " + mineures.join(", ") + ")");
    else
        lignes << QString("BILAN|ECHEC|%1 sur %2 OK. PANNE MAJEURE : %3 : START sera refusé")
                  .arg(nbOk).arg(total).arg(critiquesEnEchec.join(", "));
    return lignes;
}

MaterielReel::~MaterielReel()
{
    arretUrgence();
}

bool MaterielReel::estOk() const
{
    return servo.estOk() && moteur.estOk() && lidar.estOk();
}

void MaterielReel::arretUrgence()
{
    moteur.arreter();
    servo.setPosition(0);
    vitesseActuelle = 0;
}

void MaterielReel::deplacer(double vitesse, double direction)
{
    // Même règle que MaterielSimule : sans START, on ne roule pas
    if (!marche) vitesse = 0;
    vitesse   = qBound(-Reglages::VITESSE_PLAFOND, vitesse, Reglages::VITESSE_PLAFOND);
    direction = qBound(-1.0, direction, 1.0);

    // Passage direct avant <-> arrière : on marque l'arrêt une fois
    if (vitesse * vitesseActuelle < 0) moteur.arreter();

    moteur.setVitesse(vitesse);
    servo.setPosition(direction);
    vitesseActuelle = vitesse;
    emit newState(vitesse, direction);
}

void MaterielReel::lireLidar()
{
    if (!lidar.estOk()) { timerLidar.stop(); return; }
    // Moins de 60 mesures sur un tour : trame inutilisable, on l'ignore
    if (lidar.lire(distanceLidar) < 60) return;
    depuisDerniereTrame.restart();
    arriere = tfminiArriere.lire();     // avant newDistances : le comportement a la valeur fraîche
    emit newDistances();
}

void MaterielReel::surveiller()
{
    if (vitesseActuelle != 0 && depuisDerniereTrame.elapsed() > Reglages::CHIEN_DE_GARDE_MS) {
        qWarning() << "Plus de lidar depuis" << depuisDerniereTrame.elapsed() << "ms : arrêt";
        arretUrgence();
        emit newState(0, 0);
    }
}
