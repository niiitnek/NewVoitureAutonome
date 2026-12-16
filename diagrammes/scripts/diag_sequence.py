# Diagramme de séquence UML (matplotlib) : START puis un tour de lidar en conduite PI.
import sys
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyArrowPatch, Rectangle, Polygon

plt.rcParams["font.family"] = "DejaVu Sans"
FS = 9

participants = [
    ("Interface PC", "UiVoitureReelV2", True),
    ("serveurLidar", "TcpServeur", False),
    ("serveurVoiture", "TcpServeur", False),
    ("serveurAutotest", "TcpServeur", False),
    ("materiel", "MaterielReel", False),
    ("lidar", "RpLidar", False),
    ("tfminiArriere", "TFmini", False),
    ("conduite", "SuivreCouloir", False),
    ("pid", "CorrecteurPID", False),
    ("moteur", "MotorDriverMD04", False),
    ("servo", "ServoMoteur", False),
]
DX = 1.65
X = {p[0]: 0.9 + i * DX for i, p in enumerate(participants)}
Y0 = 0.0          # haut des têtes
YFIN = -29.3      # bas des lignes de vie
ACT_W = 0.13

fig, ax = plt.subplots(figsize=(19.6, 17.45))
ax.set_xlim(-0.2, X["servo"] + 1.0)
ax.set_ylim(YFIN - 0.4, 1.3)
ax.axis("off")

# --- têtes et lignes de vie
for nom, cl, acteur in participants:
    x = X[nom]
    if acteur:
        # petit bonhomme UML
        ax.add_patch(plt.Circle((x, 0.95), 0.12, fill=False, lw=1.2))
        ax.plot([x, x], [0.83, 0.45], color="k", lw=1.2)
        ax.plot([x - 0.2, x + 0.2], [0.72, 0.72], color="k", lw=1.2)
        ax.plot([x, x - 0.16], [0.45, 0.2], color="k", lw=1.2)
        ax.plot([x, x + 0.16], [0.45, 0.2], color="k", lw=1.2)
        ax.text(x, 0.05, f"{nom}\n({cl})", ha="center", va="top", fontsize=FS)
        top = -0.55
    else:
        w = 1.56
        ax.add_patch(Rectangle((x - w / 2, -0.15), w, 0.75, facecolor="#DCE6F2", edgecolor="k", lw=1.1))
        ax.text(x, 0.225, f"{nom}\n: {cl}", ha="center", va="center", fontsize=FS)
        for xx0, xx1 in [(-0.62, 0.62)]:
            pass
        top = -0.15
    ax.plot([x, x], [top, YFIN], color="#777777", lw=0.9, ls=(0, (5, 4)), zorder=0)

def activation(nom, y1, y2, decal=0.0):
    x = X[nom] + decal
    ax.add_patch(Rectangle((x - ACT_W / 2, y2), ACT_W, y1 - y2, facecolor="white",
                           edgecolor="k", lw=0.9, zorder=3))

def bord(nom, vers_droite, decal=0.0):
    return X[nom] + decal + (ACT_W / 2 if vers_droite else -ACT_W / 2)

def msg(a, b, y, texte, type_="sync", da=0.0, db=0.0, haut=True):
    droite = X[b] > X[a]
    xa = bord(a, droite, da)
    xb = bord(b, not droite, db)
    if type_ == "retour":
        style, tete = (0, (4, 3)), "-|>"
        arr = FancyArrowPatch((xa, y), (xb, y), arrowstyle="->,head_length=6,head_width=3.5",
                              lw=1.0, ls=style, color="k", zorder=4)
    elif type_ == "async":
        arr = FancyArrowPatch((xa, y), (xb, y), arrowstyle="->,head_length=7,head_width=4",
                              lw=1.1, color="k", zorder=4)
    else:
        arr = FancyArrowPatch((xa, y), (xb, y), arrowstyle="-|>,head_length=7,head_width=3.5",
                              lw=1.1, color="k", zorder=4, mutation_scale=1)
    ax.add_patch(arr)
    xm = (xa + xb) / 2
    ax.text(xm, y + 0.08, texte, ha="center", va="bottom", fontsize=FS, zorder=5,
            bbox=dict(facecolor="white", edgecolor="none", pad=0.6, alpha=0.85))

def soi(nom, y, texte, h=0.45, decal=0.0, decal_retour=0.0):
    x = X[nom] + decal + ACT_W / 2
    w = 0.38
    ax.plot([x, x + w, x + w], [y, y, y - h], color="k", lw=1.1, zorder=4)
    arr = FancyArrowPatch((x + w, y - h), (X[nom] + decal_retour + ACT_W / 2, y - h),
                          arrowstyle="-|>,head_length=6,head_width=3.2", lw=1.1, color="k", zorder=4)
    ax.add_patch(arr)
    ax.text(x + w + 0.07, y - h / 2, texte, ha="left", va="center", fontsize=FS, zorder=5,
            bbox=dict(facecolor="white", edgecolor="none", pad=0.6, alpha=0.85))

def fragment(nom, garde, x1, x2, y1, y2, separations=()):
    ax.add_patch(Rectangle((x1, y2), x2 - x1, y1 - y2, fill=False, lw=1.1, edgecolor="#1F3864", zorder=2))
    lw_ = 0.48 + 0.075 * len(nom)
    ax.add_patch(Polygon([[x1, y1], [x1 + lw_, y1], [x1 + lw_, y1 - 0.2], [x1 + lw_ - 0.1, y1 - 0.32],
                          [x1, y1 - 0.32]], closed=True, facecolor="#E8EDF6", edgecolor="#1F3864",
                         lw=1.1, zorder=2))
    ax.text(x1 + 0.07, y1 - 0.16, nom, ha="left", va="center", fontsize=FS, fontweight="bold", zorder=5)
    ax.text(x1 + lw_ + 0.12, y1 - 0.16, garde, ha="left", va="center", fontsize=FS,
            style="italic", zorder=5)
    for ys, g in separations:
        ax.plot([x1, x2], [ys, ys], color="#1F3864", lw=1.0, ls=(0, (6, 4)), zorder=2)
        ax.text(x1 + 0.1, ys - 0.17, g, ha="left", va="center", fontsize=FS, style="italic", zorder=5)

def note(x, y, texte, w, h):
    ax.add_patch(Polygon([[x, y], [x + w - 0.18, y], [x + w, y - 0.18], [x + w, y - h], [x, y - h]],
                         closed=True, facecolor="#FFF8DC", edgecolor="#8A7A3A", lw=0.9, zorder=2))
    ax.text(x + 0.1, y - 0.1, texte, ha="left", va="top", fontsize=FS - 0.5, zorder=5)

# ======================= 0. AUTOTEST =======================
y = -1.15
ax.text(-0.1, y + 0.2, "0. Lancement du programme : autotest des composants", fontsize=FS + 1, fontweight="bold", ha="left")
y -= 0.5
activation("materiel", y + 0.1, y - 2.2)
soi("materiel", y, "autotest() : lidar, moteur, servo, batterie,\nbarregraphe, 5 TFmini, réseau\n→ pannesBloquantes", h=0.75)
y -= 1.45
msg("materiel", "serveurAutotest", y, "publierAutotest() → sendDatas(\"NOM|ETAT|détail\") ×13")
activation("serveurAutotest", y, y - 0.6)
msg("serveurAutotest", "Interface PC", y - 0.45, "bilan de l'autotest (port 1236)", "async")

# ======================= 1. START =======================
y -= 1.35
ax.text(-0.1, y + 0.2, "1. Démarrage par le bouton ON", fontsize=FS + 1, fontweight="bold", ha="left")
y -= 0.5
msg("Interface PC", "serveurVoiture", y, "trame \"START\" (TCP, port 1234)", "async")
activation("serveurVoiture", y, y - 2.0)
soi("serveurVoiture", y - 0.3, "lire(socket)", h=0.4)
y2 = y - 1.65
msg("serveurVoiture", "materiel", y2, "newDatas(\"START\")  «signal»\n→ recevoirSupervision(\"START\")")
activation("materiel", y2, y2 - 2.9)

ya = y2 - 0.35
xa1, xa2 = X["serveurAutotest"] - 0.65, X["lidar"] + 1.35
fragment("alt", "[pannesBloquantes vide et tensionBatterie ≥ BATTERIE_MINI (7,5 V)]", xa1, xa2, ya, ya - 2.55,
         separations=[(ya - 0.95, "[sinon]")])
soi("materiel", ya - 0.45, "marche = true", h=0.32)
msg("materiel", "serveurAutotest", ya - 1.75, "si panne bloquante : sendDatas(\"START|ECHEC|…\")")
ax.text(X["materiel"] + 0.2, ya - 2.25, "affiche « START REFUSÉ », marche reste false",
        ha="left", va="center", fontsize=FS, zorder=5)

# ======================= 2. Boucle de conduite =======================
y = ya - 3.2
ax.text(-0.1, y + 0.2, "2. Conduite : à chaque tour de lidar", fontsize=FS + 1, fontweight="bold", ha="left")
yl = y - 0.25
fragment("loop", "[timerLidar, environ toutes les 100 ms]", -0.05, X["servo"] + 0.85, yl, YFIN + 0.25)

y = yl - 0.75
soi("materiel", y + 0.3, "lireLidar()  (timeout de timerLidar)", h=0.35)
y -= 0.45
activation("materiel", y + 0.1, YFIN + 0.6)
msg("materiel", "lidar", y, "lire(distanceLidar)")
activation("lidar", y, y - 0.75)
msg("lidar", "materiel", y - 0.75, "nombre de mesures valides", "retour")
y -= 1.35
msg("materiel", "tfminiArriere", y, "lire()")
activation("tfminiArriere", y, y - 0.65)
msg("tfminiArriere", "materiel", y - 0.65, "arriere (mm, -1 = rien)", "retour")
y -= 1.25
soi("materiel", y, "emit newDistances()", h=0.32)
y -= 0.75
msg("materiel", "serveurLidar", y, "envoyerLidar() → sendDatas(\"d0;d1;…;d359\")")
activation("serveurLidar", y, y - 0.6)
msg("serveurLidar", "Interface PC", y - 0.45, "trame lidar (port 4321)", "async")

y -= 1.15
msg("materiel", "conduite", y, "conduite->arriere = arriere ;  process()")
yc1 = y
y -= 0.55
soi("conduite", y + 0.15, "gauche = moyenne(30, 90)\ndroite = moyenne(-90, -30)\ndevant = minimum du cône ±20°", h=0.75)
y -= 1.25

# alt recul / PID
xb1, xb2 = X["conduite"] - 0.6, X["servo"] + 0.8
yal = y
fragment("alt", "[enRecul ou devant < PI_DISTANCE_RECUL (250 mm)]", xb1, xb2, yal, yal - 6.0,
         separations=[(yal - 1.35, "[sinon]")])
soi("conduite", yal - 0.5, "marche arrière : vitesse = -0.18, direction = ±1\n(arrêt si TFmini arrière < 200 mm)", h=0.55)
soi("conduite", yal - 1.75, "écart = (droite - gauche) / (droite + gauche)\nsi |écart| < PI_ZONE_MORTE (0,05) : écart = 0", h=0.55)
y = yal - 2.75
msg("conduite", "pid", y, "process(écart)")
activation("pid", y, y - 0.95)
soi("pid", y - 0.2, "P + I + D, bornée à [-1 ; 1]", h=0.35)
msg("pid", "conduite", y - 0.95, "brute", "retour")
soi("conduite", y - 1.25, "direction = 0,3·directionLissee + 0,7·brute (lissage)\nsi devant < 1200 mm : + braquage vers le côté ouvert", h=0.6)
soi("conduite", y - 2.2, "vitesse : place devant, frein en virage,\nrampe +0.02 par tour, minimum 0.15", h=0.6)
y = yal - 6.55

msg("conduite", "materiel", y, "emit deplacer(vitesse, direction)  «signal»  →  deplacer(vitesse, direction)")
activation("conduite", yc1, y)
y -= 0.55
activation("materiel", y + 0.15, y - 2.85, decal=0.1)
soi("materiel", y, "si marche = false : vitesse = 0 ; bornage", h=0.32, decal=0.1, decal_retour=0.1)
y -= 0.75
msg("materiel", "moteur", y, "setVitesse(vitesse)", da=0.1)
activation("moteur", y, y - 0.4)
y -= 0.65
msg("materiel", "servo", y, "setPosition(direction)", da=0.1)
activation("servo", y, y - 0.4)
y -= 0.65
msg("materiel", "serveurVoiture", y, "emit newState → envoyerEtat() → sendDatas(\"0.18;0.12\")", da=0.1)
activation("serveurVoiture", y, y - 0.6)
msg("serveurVoiture", "Interface PC", y - 0.45, "trame état (port 1234)", "async")

note(X["pid"] - 0.45, -1.0,
     "Les connect() de Qt sont directs (même thread) :\n"
     "émettre un signal appelle le slot tout de suite.\n"
     "Flèche pleine : appel synchrone.\n"
     "Flèche ouverte : message TCP asynchrone.\n"
     "Pointillés : retour.", 4.4, 1.85)

sortie = sys.argv[1]
fig.savefig(sortie + ".png", dpi=170, bbox_inches="tight", pad_inches=0.15, facecolor="white")
fig.savefig(sortie + ".pdf", bbox_inches="tight", pad_inches=0.1)
print("ok")
