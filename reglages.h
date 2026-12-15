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
constexpr bool LIDAR_INVERSER = true;  // voiture 192.168.1.15 : true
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
// Seul le TFmini ARRIÈRE sert en conduite (choix d'Enzo, 10/12), et seulement en recul :
// obstacle derrière plus près que ça (mm, depuis le capteur) -> on arrête de reculer.
constexpr int TFMINI_ARRET_RECUL  = 200;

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
constexpr double VITESSE_PLAFOND    = 0.5;

// ---------------- Sécurité ----------------
// Sans nouvelle trame lidar pendant ce temps (ms), la voiture s'arrête.
constexpr int    CHIEN_DE_GARDE_MS  = 400;

// ---------------- Batterie et barregraphe (VALIDÉS le 10/12 avec l'élément 3d) ----------------
// Batterie : MCP3021 en I2C 0x49. Sous 7,5 V, START est refusé (demande d'Enzo),
// et la voiture s'arrête si la moyenne passe sous ce seuil en roulant.
constexpr int    BATTERIE_BUS        = 1;
constexpr int    BATTERIE_ADRESSE    = 0x49;
constexpr double BATTERIE_MINI       = 7.5;    // volts
constexpr int    BATTERIE_PERIODE_MS = 1000;   // une mesure par seconde, envoyée sur le port 1235
constexpr int    BATTERIE_MOYENNE    = 5;      // moyenne des 5 dernières mesures (5 s)
// true : si la batterie ne peut pas être lue, START est refusé aussi.
constexpr bool   BATTERIE_OBLIGATOIRE = true;
// Barregraphe : carte 8 LED + 8 boutons, MCP23008 en I2C 0x20. LED allumée quand la sortie est à 0.
constexpr int    BARRE_ADRESSE       = 0x20;
constexpr bool   BARRE_LED_ACTIVE_A_HAUT = false;
constexpr double BARRE_V_VIDE        = 6.0;    // 0 LED (même échelle que la jauge de la supervision)
constexpr double BARRE_V_PLEINE      = 8.4;    // 8 LED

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
constexpr double VITESSE_MAX      = 0.40;       //augmenter pour aller plus vite (max = 1)
constexpr double VITESSE_MIN      = 0.15;  // roues en l'air ça tourne dès 0.08 (04/12) ; marge pour le poids au sol, à vérifier au sol
constexpr double VITESSE_RECUL    = 0.18;
constexpr int    ANGLE_BRAQUAGE_MAX = 30;  // cap (degrés) qui donne direction = 1
constexpr double PENALITE_VIRAGE  = 3;     // mm par degré : préfère tout droit (était 8 : tournait trop tard)
constexpr double LISSAGE_DIRECTION = 0.3;  // 0 = pas de lissage, 0.9 = très lissé (était 0.5 : braquait trop lentement)

// ---------------- Conduite PI (SuivreCouloir, mode « rouler ») ----------------
// Direction : PI validé en test-pid le 10/12 (D plus tard). Remplaçables en argument.
constexpr double PI_KP = 1.5;
constexpr double PI_KI = 0.4;
constexpr double PI_KD = 0.1;
// Secteurs comparés par le PI : de 30° à 90° de chaque côté (comme test-pid)
constexpr int    PI_SECTEUR_DEBUT = 30;
constexpr int    PI_SECTEUR_FIN   = 90;
// Cône « droit devant » pour la vitesse et le recul : ±20° (comme le programme du collègue)
constexpr int    CONE_DEVANT = 20;
// Obstacle dans le cône plus près que ça (mm, depuis le lidar) : marche arrière.
// JAMAIS en dessous de 250 : sous LIDAR_DISTANCE_MIN = 200, le lidar ne voit plus rien.
// Le collègue recule à 350. Recule trop souvent : 250. Tape les murs : 350.
constexpr double PI_DISTANCE_RECUL   = 250;
// Fin du recul : quand le cône a au moins ça de libre (après DUREE_RECUL_MIN_MS)
constexpr double PI_DISTANCE_REPRISE = 500;
// Place devant à partir de laquelle on roule à la vitesse maximale
constexpr double PI_DISTANCE_LIBRE   = 1500;
// Vitesse maximale par défaut (remplaçable en argument). Premier essai : prudent.
constexpr double PI_VITESSE_MAX      = 0.20;
// Rampe : la vitesse monte au plus de ça par trame lidar (~10 trames/s, donc +0.2 par seconde)
constexpr double PI_RAMPE            = 0.02;
// En virage à fond (direction = ±1), vitesse multipliée par (1 - 0.4) = 0.6
constexpr double PI_FREIN_VIRAGE     = 0.3;
// Anti-zigzag (15/12) :
// Zone morte : écart gauche/droite plus petit que ça -> considéré comme « au milieu ».
// 0.05 = environ 2,5 cm de décalage dans un couloir de 1 m. 0 = désactivé (version du 10/12).
constexpr double PI_ZONE_MORTE       = 0.05;
// Lissage de la direction : 0 = aucun (version du 10/12), 0.3 = léger, 0.6 = fort.
// Trop fort : la voiture braque en retard dans les virages.
constexpr double PI_LISSAGE          = 0.3;
// Anticipation des virages (15/12) : quand un mur approche droit devant, on ajoute
// un braquage vers le côté le plus ouvert, sans attendre que le PI réagisse.
// Commence à agir à PI_VIRAGE_DISTANCE (mm) et vaut PI_VIRAGE_GAIN quand le mur est
// à PI_DISTANCE_RECUL. PI_VIRAGE_GAIN = 0 : désactivé (version du 10/12).
// Tourne encore trop tard : DISTANCE 1500 ou GAIN 0.8. Coupe trop les virages : 1000 ou 0.4.
constexpr double PI_VIRAGE_DISTANCE  = 1200;
constexpr double PI_VIRAGE_GAIN      = 0.7;

} // namespace Reglages

#endif // REGLAGES_H
