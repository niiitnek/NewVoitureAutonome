#include "materiel.h"
#include <QStringList>
#include <QNetworkInterface>
#include <QDebug>
#include "reglages.h"

Materiel::Materiel()
{
    // Ce que les classes filles annoncent part automatiquement vers l'interface.
    connect(this, &Materiel::newDistances, this, &Materiel::envoyerLidar);
    connect(this, &Materiel::newState,     this, &Materiel::envoyerEtat);

    // Les boutons ON/OFF de l'interface arrivent sur le port 1234
    connect(&serveurVoiture, &TcpServeur::newDatas,   this, &Materiel::recevoirSupervision);
    connect(&serveurVoiture, &TcpServeur::deconnecte, this, &Materiel::supervisionPerdue);

    connect(&serveurVoiture, &TcpServeur::connecte, this, [this](QString adresse) {
        qInfo().noquote() << "Interface connectée (port 1234) depuis" << adresse
                          << QString("(%1 sur 2)").arg(serveurVoiture.nombreClients());
    });
    connect(&serveurLidar, &TcpServeur::connecte, this, [](QString adresse) {
        qInfo().noquote() << "Interface connectée (port 4321, lidar) depuis" << adresse;
    });

    for (TcpServeur *srv : {&serveurLidar, &serveurVoiture, &serveurBatterie})
        if (!srv->estOk())
            qWarning() << "ÉCHEC : impossible d'ouvrir le port" << srv->port()
                       << ". Un autre programme de la voiture tourne peut-être encore : arrête-le et relance.";

    QStringList ips;
    for (const QHostAddress &ip : QNetworkInterface::allAddresses())
        if (ip.protocol() == QAbstractSocket::IPv4Protocol && !ip.isLoopback()) ips << ip.toString();
    qInfo().noquote() << QString("Serveurs prêts (lidar 4321, voiture 1234, batterie 1235). Adresse(s) IP du Pi : %1")
                         .arg(ips.isEmpty() ? QString("aucune (pas de réseau ?)") : ips.join("  "));
}

Materiel::~Materiel()
{
    serveurLidar.disconnect(this);
    serveurVoiture.disconnect(this);
    serveurBatterie.disconnect(this);
}

bool Materiel::supervisionOk() const
{
    return serveurLidar.estOk() && serveurVoiture.estOk() && serveurBatterie.estOk();
}

array<int, 360> &Materiel::getDistancesLidar()
{
    return distanceLidar; // renvoie le tableau lui-même, pas une copie
}

void Materiel::setComportement(const QString &nom)
{
    nomComportement = nom;
}

// Port 4321 : "d0;d1;...;d359"
void Materiel::envoyerLidar()
{
    QStringList liste;
    for (int d : distanceLidar) liste << QString::number(d);
    serveurLidar.sendDatas(liste.join(';'));
}

// Port 1234 : "vitesse;angle"  (angle > 0 = gauche)
void Materiel::envoyerEtat(double vitesse, double angle)
{
    serveurVoiture.sendDatas(QString::number(vitesse, 'f', 2) + ";"
                           + QString::number(angle, 'f', 2));
}

void Materiel::recevoirSupervision(QString message)
{
    message = message.trimmed();
    if (message == "START") {
        // Batterie trop faible (ou illisible) : on ne démarre pas
        if (tensionBatterie < 0 && Reglages::BATTERIE_OBLIGATOIRE) {
            qWarning() << "START REFUSÉ : batterie illisible (MCP3021 en 0x49). Voir BATTERIE_OBLIGATOIRE dans reglages.h.";
            return;
        }
        if (tensionBatterie >= 0 && tensionBatterie < Reglages::BATTERIE_MINI) {
            qWarning().noquote() << QString("START REFUSÉ : batterie à %1 V, il faut au moins %2 V. Recharge-la.")
                                    .arg(tensionBatterie, 0, 'f', 2).arg(Reglages::BATTERIE_MINI, 0, 'f', 1);
            return;
        }
        marche = true;
        qInfo().noquote() << "START reçu : la voiture roule (" + nomComportement + ").";
    }
    else if (message == "STOP") {
        marche = false;
        deplacer(0, 0);      // arrêt immédiat, sans attendre la prochaine trame lidar
        qInfo() << "STOP reçu : arrêt.";
    }
    else qInfo().noquote() << "Message inconnu reçu :" << message;
}

// Port 1235 : "tension" en volts. Sous le seuil en roulant : arrêt.
void Materiel::majBatterie(double volts)
{
    tensionBatterie = volts;
    if (volts < 0) return;
    serveurBatterie.sendDatas(QString::number(volts, 'f', 2));
    if (marche && volts < Reglages::BATTERIE_MINI) {
        marche = false;
        deplacer(0, 0);
        qWarning().noquote() << QString("BATTERIE FAIBLE (%1 V < %2 V) : arrêt. Recharge-la avant de relancer.")
                                .arg(volts, 0, 'f', 2).arg(Reglages::BATTERIE_MINI, 0, 'f', 1);
    }
}

// Sécurité : si une connexion de l'interface se perd, la voiture s'arrête.
void Materiel::supervisionPerdue()
{
    marche = false;
    deplacer(0, 0);
    qWarning() << "Interface PERDUE (port 1234) : arrêt de sécurité. Relance l'interface puis ON.";
}
