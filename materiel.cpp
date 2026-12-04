#include "materiel.h"
#include <QStringList>
#include <QNetworkInterface>
#include <QDebug>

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

// Sécurité : si une connexion de l'interface se perd, la voiture s'arrête.
void Materiel::supervisionPerdue()
{
    marche = false;
    deplacer(0, 0);
    qWarning() << "Interface PERDUE (port 1234) : arrêt de sécurité. Relance l'interface puis ON.";
}
