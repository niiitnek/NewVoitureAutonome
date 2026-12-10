#ifndef REGLAGES_H
#define REGLAGES_H

// =====================================================================
//  TOUS LES RÉGLAGES DE LA VOITURE RÉELLE SONT ICI.
//  On les ajuste avec les modes de test (voir LISEZMOI.md), dans l'ordre :
//  test-lidar, puis test-servo, puis test-moteur (ROUES EN L'AIR).
// =====================================================================

namespace Reglages {

// ---------------- Lidar ----------------
// Convention du programme (la même que le simulateur) :
//   case 180 = devant, 270 = gauche, 90 = droite, 0 = derrière.
// Le RPLidar compte ses angles dans le sens des aiguilles d'une montre :
// il faut donc les inverser.
constexpr bool LIDAR_INVERSER = false;   // VÉRIFIÉ le 04/12 : droite = 90°, gauche ~270° (capteur)
// Degrés à ajouter si le 0° du lidar ne pointe pas vers l'avant de la voiture.
// test-lidar : main devant la voiture -> "obstacle le plus proche" doit être vers 0°.
constexpr int  LIDAR_DECALAGE = 0;
// En dessous (mm) : c'est la voiture elle-même (mât, câbles, roues) -> ignoré.
constexpr int  LIDAR_DISTANCE_MIN = 200;   // mesuré le 04/12 : la voiture se voit à ~150 mm
// Au-delà (mm) : on considère que c'est "loin".
constexpr int  LIDAR_DISTANCE_MAX = 6000;
// Zone aveugle à l'arrière (fils du robot derrière le lidar) : on ne garde que
// l'avant et les 2/3 avant de chaque côté, soit de -120° à +120°.
// Tout ce qui est au-delà de cet angle (vers l'arrière) est ignoré.
constexpr int  LIDAR_ANGLE_VISIBLE = 120;

// ---------------- Mini lidars TFmini (I2C, bus 1) ----------------
// VALIDÉS le 10/12. Distance en cm. La réponse arrive décalée d'un octet :
// écrire 01 02 07, lire 8 octets, distance = octet[2] | octet[3] << 8.
// Distance >= 1300 cm : rien en vue.
constexpr int TFMINI_BUS          = 1;
constexpr int TFMINI_ARRIERE      = 0x10;   // utile : le RPLidar est aveugle derrière
constexpr int TFMINI_GAUCHE       = 0x15;
constexpr int TFMINI_AVANT_GAUCHE = 0x16;
constexpr int TFMINI_AVANT_DROIT  = 0x17;
constexpr int TFMINI_DROITE       = 0x18;

// ---------------- Servo de direction ----------------
// Largeur d'impulsion au neutre et amplitude, en millisecondes.
// L'an dernier : 1.45 au neutre. Commencer avec une PETITE amplitude :
// si le servo force en butée (il grogne), la réduire.
constexpr double SERVO_NEUTRE_MS    = 1.50;   // VALIDÉ 10/12 : roues droites
constexpr double SERVO_AMPLITUDE_MS = 0.30;   // VALIDÉ 10/12 : ne grogne pas en butée
// direction > 0 doit faire tourner À GAUCHE. Sinon : mettre true.
constexpr bool   SERVO_INVERSER     = true;   // VALIDÉ 10/12 (test-servo) : +0.5 allait à droite
// Numéro du pwmchip (-1 = recherche automatique) et canal (GPIO18 = canal 2).
constexpr int    SERVO_PWMCHIP      = -1;
constexpr int    SERVO_CANAL        = 2;
// Anti à-coups : écart minimal (en ns) avant de réécrire la position du servo.
// 5000 = 5 µs. Les roues tremblent encore : 10000. Direction pas assez fine : 2000.
constexpr long long SERVO_ZONE_MORTE_NS = 5000;

// ---------------- Moteur (MD04 en I2C) ----------------
constexpr int    MOTEUR_BUS_I2C     = 1;      // /dev/i2c-1
constexpr int    MOTEUR_ADRESSE     = 0x58;
// vitesse > 0 doit faire AVANCER. Confirmé le 04/12 : sans inversion, +0.10 fait reculer.
constexpr bool   MOTEUR_INVERSER    = true;
// Registre 3 du MD04 : 0 = réaction immédiate, 255 = 8 s pour atteindre la
// pleine vitesse. L'an dernier : 100 (environ 3 s), beaucoup trop mou.
constexpr int    MOTEUR_ACCELERATION = 20;
// Plafond absolu, quoi que demande le comportement (1 = pleine puissance).
constexpr double VITESSE_PLAFOND    = 0.35;

// ---------------- Sécurité ----------------
// Sans nouvelle trame lidar pendant ce temps (ms), la voiture s'arrête.
constexpr int    CHIEN_DE_GARDE_MS  = 400;

// ---------------- Comportement EviterObstacles ----------------
// Distances en mm, MESURÉES DEPUIS LE LIDAR (pas depuis le pare-chocs).
// À adapter à la vraie voiture : mesurer la distance lidar -> avant.
constexpr double DEMI_LARGEUR_COULOIR = 130;   // voiture 17,5 cm (mesuré le 04/12) : 87,5 mm + 4 cm de marge
constexpr double DISTANCE_LIBRE   = 2000;  // au-delà : vitesse maximale
// Couloir d'environ 1 m (04/12) : seuils baissés, sinon elle recule tout le temps dans les virages.
constexpr double DISTANCE_RECUL   = 220;   // plus aucun cap avec autant de place : marche arrière (280 avant le 10/12, demandé plus court)
// Avant de la voiture à 10 cm du lidar (mesuré le 04/12). Obstacle plus près que ça
// dans l'axe : trop tard pour l'éviter en tournant -> marche arrière même si un côté est libre.
constexpr double DISTANCE_COLLE   = 200;   // 10 cm devant le nez (250 avant le 10/12). Pas en dessous : le lidar ignore tout sous LIDAR_DISTANCE_MIN = 200
constexpr double DISTANCE_REPRISE = 550;   // dégagement suffisant : on repart
constexpr double DISTANCE_ARRIERE = 300;   // obstacle derrière : on arrête de reculer
// Un recul dure AU MOINS ce temps (sinon elle repart aussitôt et refait avant-arrière)
constexpr int    DUREE_RECUL_MIN_MS = 600;
constexpr int    DUREE_RECUL_MAX_MS = 1200;  // lidar aveugle derrière : reculs courts
// Après un recul : on repart en braquant À FOND du côté libre pendant ce temps,
// sans changer d'avis, pour vraiment sortir de la diagonale.
constexpr int    DUREE_DEGAGEMENT_MS = 700;
constexpr double VITESSE_MAX      = 0.30;
constexpr double VITESSE_MIN      = 0.15;  // roues en l'air ça tourne dès 0.08 (04/12) ; marge pour le poids au sol, à vérifier au sol
constexpr double VITESSE_RECUL    = 0.18;
constexpr int    ANGLE_BRAQUAGE_MAX = 30;  // cap (degrés) qui donne direction = 1
constexpr double PENALITE_VIRAGE  = 3;     // mm par degré : préfère tout droit (était 8 : tournait trop tard)
constexpr double LISSAGE_DIRECTION = 0.3;  // 0 = pas de lissage, 0.9 = très lissé (était 0.5 : braquait trop lentement)

} // namespace Reglages

#endif // REGLAGES_H
