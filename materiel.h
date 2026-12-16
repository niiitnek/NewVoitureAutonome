#ifndef MATERIEL_H
#define MATERIEL_H

#include <QObject>
#include <array>
#include <QStringList>
#include "tcpserveur.h"
using namespace std;

// Protocole de TON interface UiVoitureReelV2 (le même que l'élément 4, validé le 04/12) :
//   port 4321 : Pi -> PC  "d0;d1;...;d359"   (mm, case 180 = devant, 270 = gauche)
//   port 1234 : Pi -> PC  "vitesse;angle"    PC -> Pi  "START" / "STOP"
//               (ton interface y ouvre DEUX connexions : voiture et boutons)
//   port 1235 : Pi -> PC  "tension"          (volts, ex. "7.84", une fois par seconde)
//   port 1236 : AUTOTEST (ajouté le 15/12, facultatif : rien ne change si l'interface ne s'y connecte pas)
//               Pi -> PC  une trame par ligne "NOM|ETAT|détail", ETAT = OK, ATTENTION ou ECHEC :
//                   "DEBUT|11|15/12 15:40"        (début d'un autotest : vider l'affichage)
//                   "Lidar|OK|512 points, devant 1830 mm"
//                   ...
//                   "BILAN|OK|11 sur 11 OK : la voiture peut rouler"
//               Tout est renvoyé à chaque nouvelle connexion (l'interface se lance après le Pi).
//               PC -> Pi  "AUTOTEST" : refaire les tests (refusé pendant que la voiture roule)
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

    // Autotest des composants : chaque classe fille sait tester son matériel.
    // Une ligne par composant : "NOM|ETAT|détail" (voir le protocole en haut).
    virtual QStringList autotest() { return {}; }
    // Garde les lignes, les affiche dans la sortie de l'application et les envoie sur le port 1236
    void publierAutotest(const QStringList &lignes);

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

    // Composants INDISPENSABLES en panne au dernier autotest (lidar, moteur, servo, batterie).
    // Si la liste n'est pas vide, START est refusé. Les pannes mineures (TFmini, barregraphe)
    // sont seulement affichées : la voiture démarre quand même (choix d'Enzo, 16/12).
    QStringList pannesBloquantes;

private slots:
    void envoyerLidar();                                // sur newDistances
    void envoyerEtat(double vitesse, double angle);     // sur newState
    void recevoirSupervision(QString message);          // "START" / "STOP"
    void supervisionPerdue();                           // interface fermée -> arrêt

private:
    TcpServeur serveurLidar{4321};
    TcpServeur serveurVoiture{1234};
    TcpServeur serveurBatterie{1235};
    TcpServeur serveurAutotest{1236};
    QStringList dernierAutotest;          // renvoyé à chaque nouvelle connexion sur 1236
    QString nomComportement = "aucun";
};

#endif // MATERIEL_H
