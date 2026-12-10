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

### 5. Conduite (sans argument)
Le programme parle le protocole de **ton interface UiVoitureReelV2**, sans rien y changer (le même que l'élément 4) : lidar sur le port 4321, vitesse/angle et ON/OFF sur 1234, batterie sur 1235.
1. Enlève l'argument (Projets > Exécuter), puis lance le programme sur le Pi **en premier**. Il affiche `Serveurs prêts` et l'adresse IP du Pi.
2. Vérifie que `IP_VOITURE` de ton interface est bien cette adresse, puis lance l'interface sur le PC. Le Pi doit afficher `Interface connectée` (2 sur 2 pour le port 1234).
3. **ON** = START : la voiture part. **OFF** = STOP : elle s'arrête tout de suite. Fermer l'interface l'arrête aussi.
- Premier essai dans un couloir dégagé, en restant à côté. Pour aller plus vite, augmenter `VITESSE_MAX` petit à petit (le plafond absolu est `VITESSE_PLAFOND`).
- La batterie n'est pas lue : son affichage reste vide.
- Si le Pi affiche `ÉCHEC : impossible d'ouvrir le port`, un autre programme de la voiture tourne encore (par exemple le test de l'élément 4) : arrête-le et relance.

## Comment ça conduit (`EviterObstacles`)
Pour chaque cap entre -60° et +60°, le programme calcule la place libre dans un couloir de la largeur de la voiture. Il part vers le cap le plus dégagé, en préférant aller tout droit, et ralentit quand ça se rapproche. Quand plus aucun cap n'a 28 cm de libre, ou qu'un obstacle est à 15 cm du nez, il recule en braquant à l'opposé pendant au moins 0,6 s (au plus 1,2 s), puis repart 0,7 s en braquant à fond du côté libre avant de reprendre la conduite normale. Ça évite les avant-arrière rapides dans les virages. Les distances sont comptées **depuis le lidar** : mesure la distance entre le lidar et l'avant de ta voiture, et ajuste `DISTANCE_RECUL` et `DEMI_LARGEUR_COULOIR`.

## Ce qui n'est pas fait
- La batterie (MCP3021) n'est pas lue (le port 1235 est ouvert, mais rien n'est envoyé).
- Le programme n'a pas pu être essayé sur la voiture. Il compile sans erreur avec Qt 6, et le comportement a été testé sur des situations simples (couloir, mur, mur proche, lidar muet).
- Si tu tues le programme brutalement (kill -9 ou débranchement), le MD04 garde la dernière vitesse. Utilise STOP ou Ctrl+C.

### Bonus : `test-pid` (la voiture ne roule pas, seules les roues avant tournent)
Un correcteur PID (`correcteurpid.h/.cpp`) braque pour garder la voiture **au milieu du couloir**. Il compare la distance moyenne à gauche (30° à 90°) et à droite (−30° à −90°) :
- mesure = (droite − gauche) ÷ (droite + gauche), consigne = 0 (centrée) ;
- direction = Kp·erreur + Ki·intégrale + Kd·dérivée, bornée entre −1 et +1.

Arguments : `test-pid` seul (Kp = 1.5, Ki = 0, Kd = 0.1), ou `test-pid 2 0.1 0.2` pour choisir Kp, Ki et Kd.
- Carton à **droite** : les roues doivent tourner à **gauche**, et inversement.
- Roues qui tremblent : baisser Kp ou Kd. Roues qui réagissent trop peu : monter Kp.
