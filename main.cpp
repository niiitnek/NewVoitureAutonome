#include <QCoreApplication>
#include <QTimer>
#include <QDebug>
#include <QFile>
#include <QDir>
#include <QElapsedTimer>
#include <csignal>
#include <atomic>
#include "materielreel.h"
#include "eviterobstacles.h"
#include "correcteurpid.h"
#include "suivrecouloir.h"
#include "reglages.h"

// =====================================================================
//  Un seul programme, plusieurs modes (argument de la ligne de commande) :
//    ./voiture_reelle test-lidar     affiche ce que voit le lidar
//    ./voiture_reelle test-servo     braque gauche / droite        (moteur coupé)
//    ./voiture_reelle test-moteur    avance / recule doucement     (ROUES EN L'AIR)
//    ./voiture_reelle test-decision  calcule la conduite, braque, mais NE ROULE PAS
//    ./voiture_reelle test-pid [Kp Ki Kd]  braque avec un PID selon gauche/droite du lidar, NE ROULE PAS
//    ./voiture_reelle test-conduite [vmax Kp Ki Kd]  conduite PI calculée et affichée, NE ROULE PAS
//    ./voiture_reelle [rouler [vmax Kp Ki Kd]]  conduite PI sur piste, attend ON (START) de ton interface
//    ./voiture_reelle rouler-evitement  ancienne conduite (EviterObstacles), attend ON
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

    // Un AUTRE programme qui pilote aussi le servo (ancien lancement resté actif,
    // test_servo, test_comportement...) le ferait sauter d'une butée à l'autre.
    {
        const QString moi = QString::number(QCoreApplication::applicationPid());
        int autres = 0;
        for (const QString &pid : QDir("/proc").entryList(QDir::Dirs)) {
            if (pid.toInt() <= 0 || pid == moi) continue;
            QFile f("/proc/" + pid + "/cmdline");
            if (!f.open(QIODevice::ReadOnly)) continue;
            const QString cmd = QString::fromLocal8Bit(f.readAll()).replace(QChar(0), ' ').trimmed();
            if (cmd.contains("voiture") || cmd.contains("test_") || cmd.contains("/opt/")) {
                qWarning().noquote() << "ATTENTION autre programme en cours (pid" << pid << ") :" << cmd;
                autres++;
            }
        }
        if (!autres) qInfo() << "Aucun autre programme de la voiture en cours : OK";
    }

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
        static int compteur = 0;   // static : la variable doit survivre à la fin du bloc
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
        qInfo() << "Test servo, le moteur reste coupé. Une étape toutes les 3 s.";
        // Diagnostic sans terminal : la PWM est-elle activée sur le Pi ?
        QFile config("/boot/firmware/config.txt");
        bool overlay = false;
        if (config.open(QIODevice::ReadOnly))
            for (const QByteArray &l : config.readAll().split('\n'))
                if (l.contains("pwm")) { qInfo() << "config.txt :" << l.trimmed(); overlay = true; }
        if (!overlay) qInfo() << "config.txt : AUCUNE ligne pwm (il faut une ligne dtoverlay=pwm... pour GPIO18)";
        qInfo().noquote() << "Au repos :" << materiel.etatServo();
        struct Etape { double dir; const char *msg; };
        static const Etape etapes[] = {
            { 0.0, "0    : roues DROITES ?" },
            { 0.5, "+0.5 : roues vers la GAUCHE ?" },
            { 1.0, "+1   : à fond à GAUCHE (le servo grogne-t-il ?)" },
            { 0.0, "0    : droites" },
            {-0.5, "-0.5 : roues vers la DROITE ?" },
            {-1.0, "-1   : à fond à DROITE (le servo grogne-t-il ?)" },
            { 0.0, "0    : droites, fin" },
        };
        const int nb = sizeof(etapes) / sizeof(etapes[0]);
        for (int i = 0; i < nb; i++)
            QTimer::singleShot(500 + i * 3000, &materiel, [&materiel, i] {
                materiel.deplacer(0, etapes[i].dir);
                qInfo().noquote() << etapes[i].msg << materiel.etatServo();
            });
        QTimer::singleShot(500 + nb * 3000, &a, &QCoreApplication::quit);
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
        static int compteur = 0;   // static : la variable doit survivre à la fin du bloc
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
    else if (mode == "test-pid") {
        // marche reste à false : la vitesse est forcée à 0, seules les roues avant tournent.
        // But : rester au MILIEU du couloir. Mesure = (droite - gauche) / (droite + gauche)
        //   0 = centrée ; négative = plus de place à GAUCHE ; positive = plus de place à DROITE.
        // Consigne 0 -> erreur = -mesure : plus de place à gauche => erreur > 0 => braque à gauche.
        const double kp = argc > 2 ? QString(argv[2]).toDouble() : 1.5;
        const double ki = argc > 3 ? QString(argv[3]).toDouble() : 0.3;   // PI choisi le 10/12
        const double kd = argc > 4 ? QString(argv[4]).toDouble() : 0.0;   // D ajouté plus tard
        auto pid = new CorrecteurPID(0.0, kp, ki, kd, &materiel);
        static int compteur = 0;   // static : la variable doit survivre à la fin du bloc

        // Moyenne des distances valides entre deux angles voiture (positif = gauche)
        auto moyenne = [&](int de, int a) {
            double somme = 0; int n = 0;
            for (int ang = de; ang <= a; ang++) {
                int v = d[ang + 180];
                if (v > 0) { somme += qMin(v, 3000); n++; }   // > 3 m : compté comme 3 m
            }
            return n > 0 ? somme / n : 0.0;
        };

        QObject::connect(&materiel, &Materiel::newDistances, [&, pid] {
            double gauche = moyenne(30, 90);     // secteur avant-gauche
            double droite = moyenne(-90, -30);   // secteur avant-droit
            if (gauche <= 0 || droite <= 0) {    // un côté ne voit rien : on ne devine pas
                pid->reset();
                materiel.deplacer(0, 0);
                if (++compteur % 5 == 0) qInfo() << "un côté ne renvoie aucune mesure : roues droites";
                return;
            }
            double mesure = (droite - gauche) / (droite + gauche);
            double direction = pid->process(mesure);
            materiel.deplacer(0, direction);
            if (++compteur % 5) return;          // 2 affichages par seconde
            qInfo().noquote() << QString("gauche %1 mm | droite %2 mm | erreur %3 | P %4  I %5  D %6 | direction %7 (%8)")
                                 .arg(gauche, 5, 'f', 0).arg(droite, 5, 'f', 0).arg(-mesure, 5, 'f', 2)
                                 .arg(pid->termeP, 5, 'f', 2).arg(pid->termeI, 5, 'f', 2).arg(pid->termeD, 5, 'f', 2)
                                 .arg(direction, 5, 'f', 2)
                                 .arg(direction > 0.1 ? "gauche" : direction < -0.1 ? "droite" : "tout droit");
        });
        qInfo().noquote() << QString("Test PID (Kp=%1 Ki=%2 Kd=%3) : la voiture NE ROULE PAS.").arg(kp).arg(ki).arg(kd);
        qInfo() << "Approche un carton à DROITE : les roues doivent tourner à GAUCHE (et inversement).";
    }
    else if (mode == "rouler" || mode == "test-conduite") {
        // Conduite PI. Arguments facultatifs : vitesse max, Kp, Ki, Kd
        const bool pourDeVrai = (mode == "rouler");
        const double vmax = argc > 2 ? QString(argv[2]).toDouble() : Reglages::PI_VITESSE_MAX;
        const double kp   = argc > 3 ? QString(argv[3]).toDouble() : Reglages::PI_KP;
        const double ki   = argc > 4 ? QString(argv[4]).toDouble() : Reglages::PI_KI;
        const double kd   = argc > 5 ? QString(argv[5]).toDouble() : Reglages::PI_KD;
        auto conduite = new SuivreCouloir(d, vmax, kp, ki, kd, &materiel);
        static int compteur = 0;   // static : la variable doit survivre à la fin du bloc
        static bool etaitEnMarche = false;
        QObject::connect(&materiel, &Materiel::newDistances, conduite, [&, conduite, pourDeVrai] {
            // À l'arrêt (avant ON ou après OFF) : PI et rampe remis à zéro,
            // sinon la voiture partirait d'un coup au prochain ON
            if (pourDeVrai && !materiel.enMarche()) {
                conduite->reinitialiser();
                if (etaitEnMarche) qInfo() << "OFF : PI et rampe remis à zéro.";
                etaitEnMarche = false;
            } else etaitEnMarche = true;
            conduite->arriere = materiel.distanceArriere();   // TFmini arrière, utilisé en recul
            conduite->process();
        });
        QObject::connect(conduite, &Comportement::deplacer, &materiel, &Materiel::deplacer);
        QObject::connect(conduite, &Comportement::deplacer, [&, conduite, pourDeVrai] {
            static QElapsedTimer horloge;        // trames lidar par seconde (diagnostic)
            static int trames = 0;
            if (!horloge.isValid()) horloge.start();
            trames++;
            if (++compteur % 5) return;          // 2 affichages par seconde (aussi avant ON, pour le diagnostic)
            int points = 0;
            for (int v : d) if (v > 0) points++;
            double hz = trames * 1000.0 / qMax<qint64>(1, horloge.restart());
            trames = 0;
            qInfo().noquote() << QString("%11 %12 pts %13 tr/s | ").arg(materiel.enMarche() ? "ON " : "off")
                                 .arg(points, 3).arg(hz, 4, 'f', 1)
                              + QString("%1 | arrière %10 | devant %2 mm | gauche %3 | droite %4 | P %5 I %6 | direction %7 (%8) | vitesse %9")
                                 .arg(conduite->etat(), -6)
                                 .arg(conduite->devant, 5, 'f', 0).arg(conduite->gauche, 5, 'f', 0)
                                 .arg(conduite->droite, 5, 'f', 0)
                                 .arg(conduite->pid.termeP, 5, 'f', 2).arg(conduite->pid.termeI, 5, 'f', 2)
                                 .arg(conduite->direction, 5, 'f', 2)
                                 .arg(conduite->direction > 0.1 ? "gauche" : conduite->direction < -0.1 ? "droite" : "tout droit")
                                 .arg(conduite->vitesse, 5, 'f', 2)
                                 .arg(conduite->arriere > 0 ? QString::number(conduite->arriere) + " mm" : QString("rien"));
        });
        materiel.setComportement(QString("conduite PI, vmax %1, Kp %2 Ki %3 Kd %4").arg(vmax).arg(kp).arg(ki).arg(kd));
        qInfo().noquote() << QString("Conduite PI : vitesse max %1 (min %2, recul sous %3 mm), Kp=%4 Ki=%5 Kd=%6")
                             .arg(vmax).arg(Reglages::VITESSE_MIN).arg(Reglages::PI_DISTANCE_RECUL)
                             .arg(kp).arg(ki).arg(kd);
        if (pourDeVrai)
            qInfo() << "Lance maintenant ton interface UiVoitureReelV2 sur le PC, puis ON.";
        else
            qInfo() << "Test de conduite : la voiture NE ROULE PAS (vitesse affichée = celle qu'elle voudrait).";
    }
    else if (mode == "rouler-evitement") {
        materiel.setComportement("EviterObstacles");
        QObject::connect(&materiel, &Materiel::newDistances, &comportement, &Comportement::process);
        QObject::connect(&comportement, &Comportement::deplacer, &materiel, &Materiel::deplacer);
        qInfo() << "Conduite normale : lance maintenant ton interface UiVoitureReelV2 sur le PC, puis ON.";
    }
    else {
        qWarning().noquote() << "Mode inconnu :" << mode
                             << "(test-lidar, test-servo, test-moteur, test-decision, test-pid, test-conduite, rouler, rouler-evitement)";
        return 1;
    }

    if (!materiel.supervisionOk()) qWarning() << "ATTENTION : l'interface ne pourra pas se connecter (port déjà pris).";
    if (!materiel.estOk()) qWarning() << "ATTENTION : un composant est en erreur (voir plus haut).";

    int r = a.exec();
    materiel.arretUrgence();
    return r;
}
