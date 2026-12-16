# Diagramme d'objets : instantané en mode "rouler" (arguments par défaut),
# voiture en ligne droite après START.
import html, subprocess, sys

POLICE = "DejaVu Sans"
def e(t): return html.escape(t, quote=False)

def objet(nom, classe, attributs, gris=False):
    fond = "#F2F2F2" if gris else "#E3EEDC"
    bord = ' COLOR="#888888"' if gris else ""
    s = [f'<<TABLE BORDER="0" CELLBORDER="1" CELLSPACING="0" CELLPADDING="4"{bord}>']
    s.append(f'<TR><TD BGCOLOR="{fond}"><U><B>{e(nom)}</B> : {e(classe)}</U></TD></TR>')
    if attributs:
        s.append('<TR><TD ALIGN="LEFT" BALIGN="LEFT">' + "<BR/>".join(e(a) for a in attributs) + "</TD></TR>")
    s.append("</TABLE>>")
    return "".join(s)

O = {
 "materiel": objet("materiel", "MaterielReel", [
    "marche = true",
    "tensionBatterie = 7.92",
    "pannesBloquantes = [ ]   (vide)",
    "dernierAutotest = [13 lignes, BILAN|OK|11 sur 11 OK]",
    "nomComportement = \"conduite PI, vmax 0.2, Kp 1.7 Ki 0.4 Kd 0.1\"",
    "distanceLidar[180] = 1300   (devant)",
    "arriere = -1",
    "vitesseActuelle = 0.18"]),
 "srvL": objet("serveurLidar", "TcpServeur", ["lePort = 4321", "clients = [1 socket]"]),
 "srvV": objet("serveurVoiture", "TcpServeur", ["lePort = 1234", "clients = [2 sockets]"]),
 "srvB": objet("serveurBatterie", "TcpServeur", ["lePort = 1235", "clients = [1 socket]"]),
 "srvA": objet("serveurAutotest", "TcpServeur", ["lePort = 1236", "clients = [1 socket]"]),
 "servo": objet("servo", "ServoMoteur", [
    "offset = 1.5", "amp = 0.3",
    "dossier = \"/sys/class/pwm/pwmchip0/pwm2\"",
    "ok = true", "derniereDuty = 1464000"]),
 "moteur": objet("moteur", "MotorDriverMD04", []),
 "i2cM": objet("i2c", "QI2cDevice", ["adresse = 0x58", "fichier = 6"]),
 "lidar": objet("lidar", "RpLidar", ["drv = pilote connecté", "canal = /dev/ttyUSB0", "infos = \"/dev/ttyUSB0 à 115200 bauds, firmware 1.29\""]),
 "tf": objet("tfminiArriere", "TFmini", ["adresse = 0x10", "fichier = 7", "repondu = true   (répond, rien en vue)"]),
 "bat": objet("batterie", "Batterie", [
    "nombre = 5", "dernieres = [7.95, 7.93, 7.91, 7.93, 7.88]",
    "moyenne = 7.92", "instant = 7.88"]),
 "adc": objet("adc", "QI2cDevice", ["adresse = 0x49", "fichier = 8"]),
 "barre": objet("barre", "Barregraphe", ["actifHaut = false", "ok = true", "(6 LED allumées)"]),
 "puce": objet("puce", "QI2cDevice", ["adresse = 0x20", "fichier = 9"]),
 "conduite": objet("conduite", "SuivreCouloir", [
    "vitesseMax = 0.20",
    "gauche = 520", "droite = 460", "devant = 1300",
    "direction = 0.12", "directionLissee = 0.12", "vitesse = 0.18",
    "arriere = -1", "coincee = false",
    "enRecul = false", "coteRecul = 1"]),
 "pid": objet("pid", "CorrecteurPID", [
    "consigne = 0",
    "kp = 1.7", "ki = 0.4", "kd = 0.1",
    "integrale = 0.05", "erreurPrecedente = 0.061",
    "termeP = 0.104", "termeI = 0.020", "termeD = 0",
    "premierAppel = false"]),
 "evit": objet("comportement", "EviterObstacles", [
    "etatActuel = Avance", "directionLissee = 0"], gris=True),
}

dot = ['graph objets {',
       f'  graph [fontname="{POLICE}", nodesep=0.3, ranksep=0.55, pad=0.2, splines=true];',
       f'  node [shape=plain, fontname="{POLICE}", fontsize=10];',
       f'  edge [fontname="{POLICE}", fontsize=9, color="#333333"];']
for n, l in O.items():
    dot.append(f'  "{n}" [label={l}];')

def lien(a, b, lab="", style="solid", **kw):
    extra = "".join(f', {k}="{v}"' for k, v in kw.items())
    dot.append(f'  "{a}" -- "{b}" [label="{lab}", style={style}{extra}];')

for s in ["srvL", "srvV", "srvB", "srvA"]:
    lien(s, "materiel")
for p in ["servo", "moteur", "lidar", "tf", "bat", "barre"]:
    lien("materiel", p)
lien("moteur", "i2cM")
lien("bat", "adc")
lien("barre", "puce")
lien("conduite", "pid", "pid")
lien("materiel", "conduite", " newDistances() → process()\\l deplacer() → deplacer()\\l distancesLidar (référence)\\l")
lien("evit", "materiel", " distancesLidar\\l (non connecté en mode rouler)\\l", style="dashed", color="#888888", fontcolor="#666666")

dot.append('  "note" [shape=note, style=filled, fillcolor="#FFF8DC", fontsize=9, margin="0.12,0.06", '
           'label="Mode rouler, arguments par défaut,\\lvoiture en ligne droite après START.\\l'
           'Valeurs d\'exemple (descripteurs\\lde fichiers, mesures).\\l"];')
dot.append('  { rank=same; "note"; "srvL"; "srvV"; "srvB"; "srvA"; }')
dot.append('  { rank=same; "evit"; "materiel"; "conduite"; "pid"; }')
dot.append('  "note" -- "srvL" [style=invis];')
dot.append("}")

sortie = sys.argv[1]
open(sortie + ".dot", "w", encoding="utf-8").write("\n".join(dot))
subprocess.run(["dot", "-Tpng", "-Gdpi=170", sortie + ".dot", "-o", sortie + ".png"], check=True)
subprocess.run(["dot", "-Tpdf", sortie + ".dot", "-o", sortie + ".pdf"], check=True)
print("ok")
