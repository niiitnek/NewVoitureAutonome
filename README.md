# Voiture réelle : mode d'emploi

Le principe : **on ne lance pas la conduite tout de suite.** On vérifie chaque pièce l'une après l'autre avec un mode de test. Comme ça, si la voiture fait n'importe quoi, on sait laquelle est en cause. Tous les réglages sont dans **`reglages.h`**, et on n'a rien d'autre à toucher.

## Pourquoi la voiture faisait sans doute n'importe quoi

Voici les causes probables, toutes corrigées ici :

1. **Servo** : l'an dernier, la durée d'impulsion était écrite sous la forme `1.5e+06`, que le noyau refuse. Les roues pouvaient donc rester bloquées au neutre.
2. **Lidar à l'envers** : le RPLidar compte ses angles dans le sens des aiguilles d'une montre, et le programme dans l'autre sens. La gauche et la droite étaient alors inversées, si bien que la voiture fonçait vers les obstacles.
3. **Lidar qui voit la voiture** : le mât, les câbles et les roues donnent des mesures de quelques centimètres, et la voiture croyait avoir un mur collé à elle. Tout ce qui est sous 12 cm est maintenant ignoré.
4. **Moteur mou** : l'accélération du MD04 était réglée à 100, soit environ 3 s de retard sur chaque ordre. La voiture réagissait donc toujours trop tard. Elle est maintenant à 20.
5. **Moteur** : la vitesse était écrite après le sens, alors que la notice demande l'inverse. Elle ne s'appliquait donc qu'à l'ordre suivant, et un STOP pouvait ne pas arrêter la voiture.
6. **Aucun arrêt de sécurité** : maintenant, la voiture s'arrête si le lidar se tait, si la supervision se déconnecte, sur Ctrl+C et à la fermeture du programme.

## Avant de commencer (sur le Pi)

- `/boot/firmware/config.txt` doit contenir `dtoverlay=pwm-2chan,pin=18,pin2=19` (redémarrer après l'avoir ajouté).
- `i2cdetect -y 1` doit afficher **58** (le moteur).
- `ls /dev/ttyUSB0` doit exister (le lidar).
- En cas d'erreur de droits (« Permission denied »), lancer le programme avec `sudo`.

## Les étapes

Un seul programme fait tout, et c'est l'argument qui choisit le mode. Dans Qt Creator, il se règle dans **Projets > Exécuter > Arguments de la ligne de commande**. Au démarrage, le programme affiche `Servo OK`, `Moteur OK` et `Lidar OK`. Si une ligne dit EN ERREUR, régler ça d'abord.

### 1. `test-lidar` (la voiture ne bouge pas)
Le programme affiche deux fois par seconde les distances devant, à gauche, à droite et derrière, ainsi que l'obstacle le plus proche.
- Main **devant** : « plus proche » doit être vers **0°**.
- Main à **gauche** : vers **+90°**. À **droite** : vers **-90°**.
- Si la gauche et la droite sont inversées : `LIDAR_INVERSER` à `false`.
- Si c'est décalé (par exemple « devant » donne 180°) : `LIDAR_DECALAGE = 180` (ou la valeur qui convient).
- S'il y a toujours un « plus proche » à quelques centimètres sans rien autour, c'est la voiture elle-même : augmenter `LIDAR_DISTANCE_MIN`.

### 2. `test-servo` (le moteur reste coupé)
Le programme braque à gauche, puis à droite, en annonçant ce qui doit se passer.
- Si c'est inversé : `SERVO_INVERSER = true`.
- Si les roues ne sont pas droites au neutre : ajuster `SERVO_NEUTRE_MS` (par exemple 1.45).
- Si le servo grogne à fond : diminuer `SERVO_AMPLITUDE_MS`. Sinon, l'augmenter un peu pour braquer plus.

### 3. `test-moteur` : **ROUES EN L'AIR** (voiture posée sur une boîte)
Le programme fait : avance, stop, recule, stop, un peu plus vite, stop.
- Si avant et arrière sont inversés : `MOTEUR_INVERSER` à l'inverse.
- **Vérifier que chaque STOP arrête vraiment les roues.**
- Si les roues ne tournent pas à 0.15, le moteur est trop faible à cette vitesse : il faudra augmenter `VITESSE_MIN`.

### 4. `test-decision` (la voiture ne roule pas, seules les roues avant tournent)
Le comportement tourne pour de vrai, mais la vitesse est forcée à 0. Le programme affiche ce que la voiture **voudrait** faire. Pose-la au sol, mets des obstacles ou déplace-la à la main :
- Couloir libre : « tout droit », vitesse proche de 0.30.
- Obstacle devant avec de la place à gauche : « gauche ».
- Obstacle collé devant : « RECUL ».

Si les réponses n'ont pas de sens, ne pas passer à l'étape 5. Note plutôt ce qui est affiché et envoie-le-moi.

### 5. Conduite (sans argument, ou `rouler`) : voir aussi « Tests sur piste » plus bas
Le programme parle le protocole de **ton interface UiVoitureReelV2**, sans rien y changer (le même que l'élément 4) : lidar sur le port 4321, vitesse/angle et ON/OFF sur 1234, batterie sur 1235.
1. Enlève l'argument (Projets > Exécuter), puis lance le programme sur le Pi **en premier**. Il affiche `Serveurs prêts` et l'adresse IP du Pi.
2. Vérifie que `IP_VOITURE` de ton interface est bien cette adresse, puis lance l'interface sur le PC. Le Pi doit afficher `Interface connectée` (2 sur 2 pour le port 1234).
3. **ON** = START : la voiture part. **OFF** = STOP : elle s'arrête tout de suite. Fermer l'interface l'arrête aussi.
- Premier essai dans un couloir dégagé, en restant à côté. Pour aller plus vite, augmenter `VITESSE_MAX` petit à petit (le plafond absolu est `VITESSE_PLAFOND`).
- **Batterie** (validée avec l'élément 3d) : lue chaque seconde (MCP3021 en 0x49, moyenne sur 5 s), envoyée sur le port 1235 (ta jauge) et affichée sur le barregraphe (MCP23008 en 0x20 : 0 LED à 6,0 V, 8 LED à 8,4 V). Sous **7,5 V**, ON est refusé (`START REFUSÉ`) et la voiture s'arrête si la batterie passe sous ce seuil en roulant. Réglages `BATTERIE_...` et `BARRE_...` dans `reglages.h`.
- Si le Pi affiche `ÉCHEC : impossible d'ouvrir le port`, un autre programme de la voiture tourne encore (par exemple le test de l'élément 4) : arrête-le et relance.

## Comment ça conduit (`EviterObstacles`)
Pour chaque cap entre -60° et +60°, le programme calcule la place libre dans un couloir de la largeur de la voiture. Il part vers le cap le plus dégagé, en préférant aller tout droit, et ralentit quand ça se rapproche. Quand plus aucun cap n'a 28 cm de libre, ou qu'un obstacle est à 15 cm du nez, il recule en braquant à l'opposé pendant au moins 0,6 s (au plus 1,2 s), puis repart 0,7 s en braquant à fond du côté libre avant de reprendre la conduite normale. Ça évite les avant-arrière rapides dans les virages. Les distances sont comptées **depuis le lidar** : mesure la distance entre le lidar et l'avant de ta voiture, et ajuste `DISTANCE_RECUL` et `DEMI_LARGEUR_COULOIR`.

## Ce qui n'est pas fait
- Le programme n'a pas pu être essayé sur la voiture. Il compile sans erreur avec Qt 6, et le comportement a été testé sur des situations simples (couloir, mur, mur proche, lidar muet).
- Si tu tues le programme brutalement (kill -9 ou débranchement), le MD04 garde la dernière vitesse. Utilise STOP ou Ctrl+C.

### Bonus : `test-pid` (la voiture ne roule pas, seules les roues avant tournent)
Un correcteur PID (`correcteurpid.h/.cpp`) braque pour garder la voiture **au milieu du couloir**. Il compare la distance moyenne à gauche (30° à 90°) et à droite (−30° à −90°) :
- mesure = (droite − gauche) ÷ (droite + gauche), consigne = 0 (centrée) ;
- direction = Kp·erreur + Ki·intégrale + Kd·dérivée, bornée entre −1 et +1.

Arguments : `test-pid` seul (Kp = 1.5, Ki = 0, Kd = 0.1), ou `test-pid 2 0.1 0.2` pour choisir Kp, Ki et Kd.
- Carton à **droite** : les roues doivent tourner à **gauche**, et inversement.
- Roues qui tremblent : baisser Kp ou Kd. Roues qui réagissent trop peu : monter Kp.


## Tests sur piste : conduite PI (ajoutée le 10/12)

La conduite normale (sans argument, ou `rouler`) utilise maintenant **le PI validé en `test-pid`** (`suivrecouloir.h/.cpp`). L'ancienne conduite reste disponible avec l'argument `rouler-evitement`.

**Comment elle conduit :**
- **Direction** : le PI garde la voiture au milieu du couloir (gauche 30° à 90° contre droite −30° à −90°, comme `test-pid`).
- **Vitesse** : elle dépend de la place libre droit devant (cône de ±20°), entre `VITESSE_MIN` (0,15) et la vitesse max. Elle baisse en virage et monte doucement (+0,02 par tour de lidar, soit environ +0,2 par seconde).
- **Recul** : si un obstacle est à moins de 25 cm du lidar dans le cône, la voiture recule (0,6 s à 1,2 s) en braquant pour que le nez parte du côté libre. Elle repart quand le cône a 50 cm de libre.
- **TFmini arrière (0x10)** : seulement pendant un recul. S'il voit un obstacle à moins de 20 cm (`TFMINI_ARRET_RECUL`), la voiture arrête de reculer. Si elle est bloquée devant ET derrière, elle s'arrête (« COINCÉE ») jusqu'à ce que la place se libère. Les autres TFmini ne servent pas en conduite.
- **OFF** : le PI et la rampe sont remis à zéro, donc au ON suivant elle repart doucement.

**Arguments** (Projets > Exécuter) : `rouler [vitesse_max] [Kp] [Ki] [Kd]`
- `rouler` : vitesse max 0,20, Kp 1.5, Ki 0.3, Kd 0 ;
- `rouler 0.25` : un peu plus vite ;
- `rouler 0.20 2 0.3 0` : Kp plus fort.

**Ordre conseillé :**
1. `test-conduite` (la voiture **ne roule pas**) : pose-la dans la piste et regarde la sortie. Au milieu d'une ligne droite, elle doit afficher « tout droit » et une vitesse vers 0,20. Décalée vers un mur, elle doit braquer vers l'autre côté. Main à 20 cm devant : « RECUL ».
2. `rouler`, puis ton interface, puis **ON**, sur une ligne droite. Reste à côté, la main prête sur OFF.
3. Si elle avance bien : `rouler 0.25`, puis `rouler 0.30` (plafond absolu : `VITESSE_PLAFOND` = 0,35).

**Ce que tu peux voir, et quoi changer :**
| Ce que tu vois | Réglage |
|---|---|
| Ne démarre pas au sol (ou cale en virage) | `VITESSE_MIN` 0.15 → 0.18 dans reglages.h |
| Zigzague d'un mur à l'autre | Kp plus petit (`rouler 0.20 1 0.3 0`), ou Ki à 0 |
| Prend les virages trop tard, frôle le mur extérieur | Kp plus grand (`rouler 0.20 2 0.3 0`) |
| Recule trop souvent | `PI_DISTANCE_RECUL` 250 → 230 (pas en dessous de 220 : sous 200 mm le lidar ne voit plus rien) |
| Tape les murs avant de reculer | `PI_DISTANCE_RECUL` 250 → 350 (comme le programme du collègue) |
| Recule jusqu'à toucher l'obstacle derrière | `TFMINI_ARRET_RECUL` 200 → 300 |
| Trop lente en ligne droite | vitesse max en argument |

Pendant la conduite, la sortie affiche deux fois par seconde : état, place devant, gauche, droite, termes P et I, direction et vitesse. **Si la voiture fait quelque chose de bizarre, copie-moi ces lignes.**

## Autotest des composants (ajouté le 15/12)

À chaque lancement, quel que soit le mode, le programme interroge **vraiment** chaque composant avant de faire quoi que ce soit. Il ne fait tourner ni le moteur ni le servo, donc la voiture peut être posée au sol :

| Composant | Ce qui est vérifié |
|---|---|
| Lidar | un tour complet de mesures (au moins 60 points), port, firmware, santé |
| Moteur MD04 (0x58) | il répond quand on relit son registre 7 (version de son logiciel) |
| Servo | la PWM est activée et au neutre (relu dans sysfs) |
| Batterie (0x49) | une lecture ; ATTENTION si sous `BATTERIE_MINI` |
| Barregraphe (0x20) | il répond, et les 8 LED s'allument 0,4 s (contrôle à l'œil) |
| 5 TFmini (0x10, 0x15 à 0x18) | chacun répond (« rien en vue » compte comme une réponse) |
| Réseau | les 4 ports sont ouverts, adresse IP du Pi |

Le résultat s'affiche en tableau dans la sortie de l'application (lignes en échec en rouge), puis le bilan : la voiture peut rouler si lidar, moteur, servo et batterie sont OK.

Il part aussi vers l'interface sur le **port 1236** (nouveau, les autres ne changent pas), une trame par ligne `NOM|ETAT|détail`. Il est renvoyé à chaque connexion, et l'interface peut envoyer `AUTOTEST` pour refaire les tests (refusé pendant que la voiture roule). Le code à ajouter dans UiVoitureReelV2 est dans `sae/UiVoitureReelV2_autotest/` (ton interface avec les tests sous ON/OFF).

Chaque composant a un POIDS (tableau POIDS en haut de l'autotest dans materielreel.cpp, choix d'Enzo du 16/12) : BLOQUANT (lidar, moteur, servo, batterie illisible ou sous 7,5 V) = rouge et START refusé ; MINEUR (les 5 TFmini) = orange, la voiture démarre ; INFO (barregraphe, réseau) = rouge, la voiture démarre.
