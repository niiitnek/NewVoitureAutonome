#include <QCoreApplication>
#include <QTimer>
#include <QDebug>
#include <csignal>
#include <atomic>
#include "materielreel.h"
#include "eviterobstacles.h"

// =====================================================================
//  Un seul programme, plusieurs modes (argument de la ligne de commande) :
//    ./voiture_reelle test-lidar     affiche ce que voit le lidar
//    ./voiture_reelle test-servo     braque gauche / droite        (moteur coupé)
//    ./voiture_reelle test-moteur    avance / recule doucement     (ROUES EN L'AIR)
//    ./voiture_reelle test-decision  calcule la conduite, braque, mais NE ROULE PAS
//    ./voiture_reelle                conduite normale, attend ON (START) de ton interface
//  Dans Qt Creator : Projets > Exécuter > Arguments de la ligne de commande.
//  Ctrl+C (ou le bouton stop) arrête le moteur proprement.
// =====================================================================

static std::atomic<bool> arretDemande{false};
static void surSignal(int) { arretDemande = true; }

static QString texte(int d) { return d > 0 ? QString::number(d) + " mm" : QString("---"); }

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);
    const QString mode = argc > 1 ? QString(argv[1]) : QString("rouler");

    std::signal(SIGINT, surSignal);
    std::signal(SIGTERM, surSignal);

    MaterielReel materiel;
    array<int, 360> &d = materiel.getDistancesLidar();

    // Ctrl+C : on quitte la boucle, les destructeurs arrêtent moteur et servo
    QTimer surveillanceSignal;
    QObject::connect(&surveillanceSignal, &QTimer::timeout, [&] {
        if (arretDemande) { materiel.arretUrgence(); a.quit(); }
    });
    surveillanceSignal.start(50);

    // Étapes temporisées pour les tests servo et moteur
    auto etape = [&](int ms, const QString &msg, double v, double dir) {
        QTimer::singleShot(ms, &materiel, [&materiel, msg, v, dir] {
            qInfo().noquote() << msg;
            materiel.deplacer(v, dir);
        });
    };

    EviterObstacles comportement(d);

    if (mode == "test-lidar") {
        int compteur = 0;
        QObject::connect(&materiel, &Materiel::newDistances, [&] {
            if (++compteur % 5) return;          // 2 affichages par seconde
            int iMin = -1;
            for (int i = 0; i < 360; i++) if (d[i] > 0 && (iMin < 0 || d[i] < d[iMin])) iMin = i;
            qInfo().noquote() << "devant" << texte(d[180]) << "| gauche" << texte(d[270])
                              << "| droite" << texte(d[90]) << "| derrière" << texte(d[0])
                              << "| plus proche :" << (iMin < 0 ? QString("aucun") :
                                 QString("%1 mm à %2°").arg(d[iMin]).arg(iMin - 180));
        });
        qInfo() << "Mets ta main DEVANT : 'plus proche' doit être vers 0°."
                << "À GAUCHE : vers +90°. À DROITE : vers -90°.";
    }
    else if (mode == "test-servo") {
        materiel.autoriser(true);
        qInfo() << "Test servo, le moteur reste coupé.";
        etape(500,   "neutre : roues DROITES ?", 0, 0);
        etape(2500,  "direction +0.5 : roues vers la GAUCHE ?", 0, 0.5);
        etape(4500,  "direction +1 : à fond à GAUCHE (le servo ne doit pas grogner)", 0, 1);
        etape(6500,  "neutre", 0, 0);
        etape(8500,  "direction -0.5 : roues vers la DROITE ?", 0, -0.5);
        etape(10500, "direction -1 : à fond à DROITE", 0, -1);
        etape(12500, "neutre, fin", 0, 0);
        QTimer::singleShot(13500, &a, &QCoreApplication::quit);
    }
    else if (mode == "test-moteur") {
        materiel.autoriser(true);
        qInfo() << "!!! ROUES EN L'AIR !!! Début dans 3 secondes.";
        etape(3000,  "vitesse +0.15 : les roues doivent tourner en MARCHE AVANT", 0.15, 0);
        etape(5000,  "STOP : les roues doivent s'arrêter", 0, 0);
        etape(7000,  "vitesse -0.15 : MARCHE ARRIÈRE", -0.15, 0);
        etape(9000,  "STOP", 0, 0);
        etape(10000, "vitesse +0.25 (un peu plus vite)", 0.25, 0);
        etape(12000, "STOP, fin", 0, 0);
        QTimer::singleShot(13000, &a, &QCoreApplication::quit);
    }
    else if (mode == "test-decision") {
        // marche reste à false : MaterielReel force la vitesse à 0, seul le servo bouge
        int compteur = 0;
        QObject::connect(&materiel, &Materiel::newDistances, &comportement, &Comportement::process);
        QObject::connect(&comportement, &Comportement::deplacer, &materiel, &Materiel::deplacer);
        QObject::connect(&comportement, &Comportement::deplacer, [&](double v, double dir) {
            if (++compteur % 5) return;
            qInfo().noquote() << QString("voudrait : vitesse %1  direction %2 (%3)   devant %4 mm   [%5]")
                                 .arg(v, 5, 'f', 2).arg(dir, 5, 'f', 2)
                                 .arg(v < 0 ? "RECUL" : dir > 0.2 ? "gauche" : dir < -0.2 ? "droite" : "tout droit")
                                 .arg(comportement.placeLibre(0), 0, 'f', 0)
                                 .arg(comportement.etat());
        });
        qInfo() << "Test de décision : la voiture NE ROULE PAS. Déplace-la à la main"
                << "ou mets des obstacles, et regarde ce qu'elle voudrait faire.";
    }
    else {
        materiel.setComportement("EviterObstacles");
        QObject::connect(&materiel, &Materiel::newDistances, &comportement, &Comportement::process);
        QObject::connect(&comportement, &Comportement::deplacer, &materiel, &Materiel::deplacer);
        qInfo() << "Conduite normale : lance maintenant ton interface UiVoitureReelV2 sur le PC, puis ON.";
    }

    if (!materiel.supervisionOk()) qWarning() << "ATTENTION : l'interface ne pourra pas se connecter (port déjà pris).";
    if (!materiel.estOk()) qWarning() << "ATTENTION : un composant est en erreur (voir plus haut).";

    int r = a.exec();
    materiel.arretUrgence();
    return r;
}
