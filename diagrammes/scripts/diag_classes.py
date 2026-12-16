# Génère le diagramme de classes UML (Graphviz) du projet voiture_reelle.
import html, subprocess, sys

POLICE = "DejaVu Sans"

def e(t):
    return html.escape(t, quote=False)

def classe(nom, attributs, methodes, abstraite=False, stereo=None, externe=False, entete="#DCE6F2"):
    if externe:
        entete = "#EDEDED"
    titre = f"<I>{e(nom)}</I>" if abstraite else f"<B>{e(nom)}</B>"
    if abstraite:
        titre = f"<B><I>{e(nom)}</I></B>"
    lignes = [f'<TABLE BORDER="0" CELLBORDER="1" CELLSPACING="0" CELLPADDING="4">']
    st = f'<FONT POINT-SIZE="9">«{e(stereo)}»</FONT><BR/>' if stereo else ""
    lignes.append(f'<TR><TD BGCOLOR="{entete}">{st}{titre}</TD></TR>')
    def bloc(items):
        if not items:
            return '<TR><TD> </TD></TR>'
        txt = []
        for it in items:
            ital = it.startswith("*")
            it = it.lstrip("*")
            s = e(it)
            if ital:
                s = f"<I>{s}</I>"
            txt.append(s)
        return '<TR><TD ALIGN="LEFT" BALIGN="LEFT">' + "<BR/>".join(txt) + "</TD></TR>"
    if not externe:
        lignes.append(bloc(attributs))
        lignes.append(bloc(methodes))
    lignes.append("</TABLE>")
    return "<" + "".join(lignes) + ">"

C = {}
C["QObject"] = classe("QObject", [], [], externe=True, stereo="Qt")
C["QTimer"] = classe("QTimer", [], [], externe=True, stereo="Qt")

C["Materiel"] = classe("Materiel", [
    "# distanceLidar : array<int,360>",
    "# marche : bool = false",
    "# tensionBatterie : double = -1",
    "# pannesBloquantes : QStringList",
    "- serveurLidar : TcpServeur {4321}",
    "- serveurVoiture : TcpServeur {1234}",
    "- serveurBatterie : TcpServeur {1235}",
    "- serveurAutotest : TcpServeur {1236}",
    "- dernierAutotest : QStringList",
    "- nomComportement : QString",
], [
    "+ getDistancesLidar() : array<int,360>&",
    "+ setComportement(nom : QString)",
    "+ supervisionOk() : bool",
    "+ enMarche() : bool",
    "+ autotest() : QStringList  «virtuelle»",
    "+ publierAutotest(lignes : QStringList)",
    "*+ deplacer(vitesse : double, angle : double)  «slot»",
    "+ majBatterie(volts : double)  «slot»",
    "+ newDistances()  «signal»",
    "+ newState(vitesse : double, angle : double)  «signal»",
    "- envoyerLidar()  «slot»",
    "- envoyerEtat(vitesse : double, angle : double)  «slot»",
    "- recevoirSupervision(message : QString)  «slot»",
    "- supervisionPerdue()  «slot»",
], abstraite=True)

C["MaterielReel"] = classe("MaterielReel", [
    "- servo : ServoMoteur",
    "- moteur : MotorDriverMD04",
    "- lidar : RpLidar",
    "- tfminiArriere : TFmini",
    "- batterie : Batterie",
    "- barre : Barregraphe",
    "- arriere : int = -1",
    "- timerLidar, timerSurveillance : QTimer",
    "- depuisDerniereTrame : QElapsedTimer",
    "- vitesseActuelle : double = 0",
], [
    "+ estOk() : bool",
    "+ autoriser(m : bool)",
    "+ arretUrgence()",
    "+ etatServo() : QString",
    "+ distanceArriere() : int",
    "+ autotest() : QStringList",
    "+ deplacer(vitesse : double, direction : double)  «slot»",
    "- lireLidar()  «slot»",
    "- surveiller()  «slot»",
])

C["TcpServeur"] = classe("TcpServeur", [
    "- monServeur : QTcpServer",
    "- clients : QList<QTcpSocket*>",
    "- lePort : int",
], [
    "+ estOk() : bool",
    "+ nombreClients() : int",
    "+ port() : int",
    "+ sendDatas(datas : QString)  «slot»",
    "+ newDatas(datas : QString)  «signal»",
    "+ connecte(adresse : QString)  «signal»",
    "+ deconnecte()  «signal»",
    "- newConnection()  «slot»",
    "- lire(socket : QTcpSocket*)",
    "- fermer(socket : QTcpSocket*)",
])

C["Comportement"] = classe("Comportement", [
    "# distancesLidar : array<int,360>&",
], [
    "+ process()  «slot, virtuelle»",
    "+ deplacer(vitesse : double, angle : double)  «signal»",
])

C["EviterObstacles"] = classe("EviterObstacles", [
    "- etatActuel : Etat = Avance",
    "- coteRecul : int = 1",
    "- directionLissee : double = 0",
    "- chrono : QElapsedTimer",
], [
    "+ placeLibre(cap : int) : double",
    "+ placeDerriere() : double",
    "+ etat() : QString",
    "+ process()  «slot»",
])

C["Etat"] = '<<TABLE BORDER="0" CELLBORDER="1" CELLSPACING="0" CELLPADDING="4"><TR><TD BGCOLOR="#DCE6F2"><FONT POINT-SIZE="9">«enumeration»</FONT><BR/><B>EviterObstacles::Etat</B></TD></TR><TR><TD ALIGN="LEFT" BALIGN="LEFT">Avance<BR/>Recul<BR/>Degagement</TD></TR></TABLE>>'

C["SuivreCouloir"] = classe("SuivreCouloir", [
    "+ gauche, droite, devant : double",
    "+ vitesse, direction : double",
    "+ arriere : int = -1",
    "+ coincee : bool = false",
    "+ pid : CorrecteurPID",
    "- vitesseMax : double",
    "- enRecul : bool = false",
    "- coteRecul : double = 1",
    "- directionLissee : double = 0",
    "- chrono : QElapsedTimer",
], [
    "+ reinitialiser()",
    "+ etat() : QString",
    "+ process()  «slot»",
    "- moyenne(de : int, a : int) : double",
])

C["Correcteur"] = classe("Correcteur", [
    "# consigne : double",
], [
    "*+ process(entree : double) : double  «slot»",
], abstraite=True)

C["CorrecteurPID"] = classe("CorrecteurPID", [
    "+ termeP, termeI, termeD : double",
    "- kp, ki, kd : double",
    "- integrale : double = 0",
    "- erreurPrecedente : double = 0",
    "- premierAppel : bool = true",
    "- chrono : QElapsedTimer",
], [
    "+ reset()",
    "+ process(entree : double) : double  «slot»",
])

C["CorrecteurProportionnel"] = classe("CorrecteurProportionnel", [
    "- kp : double",
], [
    "+ process(entree : double) : double  «slot»",
])

C["ServoMoteur"] = classe("ServoMoteur", [
    "- offset, amp : double",
    "- dossier : QString",
    "- ok : bool",
    "- derniereDuty : qint64 = -1",
], [
    "+ estOk() : bool",
    "+ chemin() : QString",
    "+ setPosition(position : double)",
    "+ etat() : QString",
    "- ecrire(fichier : QString, valeur : qint64) : bool",
    "- chercherPwmChip() : int  {static}",
])

C["MotorDriverMD04"] = classe("MotorDriverMD04", [
    "- i2c : QI2cDevice",
], [
    "+ estOk() : bool",
    "+ setVitesse(vitesse : double)",
    "+ arreter()",
    "+ lireRegistre(registre : uchar, valeur : uchar&) : bool",
])

C["RpLidar"] = classe("RpLidar", [
    "- drv : sl::ILidarDriver*",
    "- canal : sl::IChannel*",
    "- infos : QString",
], [
    "+ estOk() : bool",
    "+ lire(distances : array<int,360>&) : int",
    "+ description() : QString",
])

C["TFmini"] = classe("TFmini", [
    "- fichier : int = -1",
    "- adresse : int",
    "- repondu : bool = false",
], [
    "+ estOk() : bool",
    "+ lire() : int",
    "+ aRepondu() : bool",
])

C["Batterie"] = classe("Batterie", [
    "- adc : QI2cDevice",
    "- timer : QTimer",
    "- dernieres : QList<double>",
    "- nombre : int",
    "- moyenne, instant : double",
], [
    "+ lireInstantanee() : double",
    "+ tension() : double",
    "+ derniere() : double",
    "+ nouvelleTension(volts : double)  «signal»",
    "- mesurer()  «slot»",
])

C["Barregraphe"] = classe("Barregraphe", [
    "- puce : QI2cDevice",
    "- actifHaut : bool",
    "- ok : bool",
], [
    "+ estOk() : bool",
    "+ motifBrut(octet : uchar) : bool",
    "+ motif(leds : uchar) : bool",
    "+ niveau(n : int) : bool",
    "+ eteindre() : bool",
    "+ relireDirection(valeur : uchar&) : bool",
])

C["QI2cDevice"] = classe("QI2cDevice", [
    "- fichier : int = -1",
    "- adresse : uchar",
], [
    "+ estOuvert() : bool",
    "+ writeRegister(registre, valeur : uchar) : bool",
    "+ readRegister(registre : uchar, valeur : uchar&) : bool",
    "+ readBytes(data : uchar*, nombre : int) : bool",
])

dot = [f'digraph classes {{',
       f'  graph [rankdir=TB, fontname="{POLICE}", nodesep=0.35, ranksep=0.55, splines=ortho, pad=0.2, newrank=true];',
       f'  node  [shape=plain, fontname="{POLICE}", fontsize=10];',
       f'  edge  [fontname="{POLICE}", fontsize=9, color="#333333"];']
for n, lab in C.items():
    dot.append(f'  "{n}" [label={lab}];')

def herite(parent, enfant):
    dot.append(f'  "{parent}" -> "{enfant}" [dir=back, arrowtail=empty, arrowsize=1.1];')

def compo(tout, partie, mult="1"):
    dot.append(f'  "{tout}" -> "{partie}" [dir=back, arrowtail=diamond, headlabel="{mult}", labeldistance=1.6];')

for c in ["Materiel", "Comportement", "Correcteur", "TcpServeur", "Batterie", "QI2cDevice"]:
    herite("QObject", c)
herite("Materiel", "MaterielReel")
herite("Comportement", "EviterObstacles")
herite("Comportement", "SuivreCouloir")
herite("Correcteur", "CorrecteurPID")
herite("Correcteur", "CorrecteurProportionnel")

compo("Materiel", "TcpServeur", "4")
for p in ["ServoMoteur", "MotorDriverMD04", "RpLidar", "TFmini", "Batterie", "Barregraphe"]:
    compo("MaterielReel", p)
compo("SuivreCouloir", "CorrecteurPID")
for t in ["MotorDriverMD04", "Batterie", "Barregraphe"]:
    compo(t, "QI2cDevice")
dot.append('  "EviterObstacles" -> "Etat" [arrowhead=vee, style=solid, xlabel=" etatActuel"];')

# L'autotest crée 5 TFmini temporaires (un par adresse I2C)
dot.append('  "MaterielReel" -> "TFmini" [style=dashed, arrowhead=vee, headlabel="«crée» ×5\\n(autotest)", labeldistance=4.5, labelangle=-35];')

# Liens créés dans main() par connect() et par le tableau partagé
dot.append('  "Comportement" -> "Materiel" [style=dashed, arrowhead=vee, xlabel="«utilise»"];')
dot.append('  "Note" [shape=note, style=filled, fillcolor="#FFF8DC", fontsize=9, '
           'label="Liens créés dans main() :\\l  • newDistances() → process()\\l  • deplacer() → deplacer()\\l  • distancesLidar : référence\\l     sur le tableau de Materiel\\l"];')
dot.append('  "Note" -> "Comportement" [style=dashed, arrowhead=none];')
dot.append('  { rank=same; "Materiel"; "Comportement"; "Note"; }')
dot.append('  "QTimer" [style=invis];')
dot.append("}")

sortie = sys.argv[1]
open(sortie + ".dot", "w", encoding="utf-8").write("\n".join(dot))
subprocess.run(["dot", "-Tpng", "-Gdpi=170", sortie + ".dot", "-o", sortie + ".png"], check=True)
subprocess.run(["dot", "-Tpdf", sortie + ".dot", "-o", sortie + ".pdf"], check=True)
print("ok")
