#ifndef MATERIEL_H
#define MATERIEL_H

#include <QObject>
#include <array>
#include "tcpserveur.h"
using namespace std;

// Protocole de TON interface UiVoitureReelV2 (le même que l'élément 4, validé le 04/12) :
//   port 4321 : Pi -> PC  "d0;d1;...;d359"   (mm, case 180 = devant, 270 = gauche)
//   port 1234 : Pi -> PC  "vitesse;angle"    PC -> Pi  "START" / "STOP"
//               (ton interface y ouvre DEUX connexions : voiture et boutons)
//   port 1235 : Pi -> PC  "tension"          (volts, ex. "7.84", une fois par seconde)
// Chaque trame est une QString envoyée par QDataStream (Qt_5_0).

class Materiel : public QObject
{
    Q_OBJECT
public:
    explicit Materiel();
    // Plus de signaux des serveurs pendant la destruction (deplacer() n'existe alors plus)
    ~Materiel() override;
    array<int,360> & getDistancesLidar();

    // Nom du comportement actif (affiché dans la sortie de l'application)
    void setComportement(const QString &nom);

    // false si un des trois ports n'a pas pu s'ouvrir (autre programme encore lancé ?)
    bool supervisionOk() const;

    // true entre ON (START) et OFF (STOP)
    bool enMarche() const { return marche; }

public slots:
    // En slot pour que le comportement puisse s'y connecter avec connect()
    virtual void deplacer(double vitesse, double angle)=0;
    // Nouvelle tension de batterie (volts, -1 = inconnue) : envoi sur le port 1235,
    // et arrêt si elle passe sous Reglages::BATTERIE_MINI en roulant.
    void majBatterie(double volts);
signals:
    //Prévenir les autres classes (la stratégie) que le tableau lidar est à jour.
    void newDistances();
    //Prévenir les autres classes (l’IHM) de la vitesse et de l’angle actuels.
    void newState(double vitesse, double angle);
protected :
    // 360 distances, une par degré
    //   case i = distance à l'angle (i - 180)
    //   case 180 = avant, case 90 = droite (-90°), case 270 = gauche (+90°)
    array<int, 360> distanceLidar{};

    // Autorisation de rouler. false au démarrage : la voiture attend le START (bouton ON).
    // Les classes filles doivent la respecter dans deplacer().
    bool marche = false;

    // Dernière tension de batterie connue (moyenne), -1 = jamais lue
    double tensionBatterie = -1;

private slots:
    void envoyerLidar();                                // sur newDistances
    void envoyerEtat(double vitesse, double angle);     // sur newState
    void recevoirSupervision(QString message);          // "START" / "STOP"
    void supervisionPerdue();                           // interface fermée -> arrêt

private:
    TcpServeur serveurLidar{4321};
    TcpServeur serveurVoiture{1234};
    TcpServeur serveurBatterie{1235};
    QString nomComportement = "aucun";
};

#endif // MATERIEL_H
