#ifndef SERVOMOTEUR_H
#define SERVOMOTEUR_H

#include <QString>

// Servo de direction piloté par la PWM matérielle du Pi 5 (sysfs).
// Corrige deux bugs de l'an dernier :
//  - la durée était écrite en double ("1.5e+06"), refusée par le noyau :
//    les roues restaient au neutre ;
//  - le pwmchip était écrit en dur (pwmchip2 alors que le wiki dit pwmchip0).
class ServoMoteur
{
public:
    // offset_ms : impulsion au neutre ; amp_ms : écart pour position = +/-1
    ServoMoteur(double offset_ms, double amp_ms);
    ~ServoMoteur();                       // remet au neutre

    bool estOk() const { return ok; }
    QString chemin() const { return dossier; }
    void setPosition(double position);    // -1 ... +1
    QString etat() const;                 // relit period, duty_cycle, enable dans sysfs

private:
    bool ecrire(const QString &fichier, qint64 valeur);
    static int chercherPwmChip();

    double offset, amp;
    QString dossier;                      // ex. /sys/class/pwm/pwmchip0/pwm2
    bool ok = false;
    qint64 derniereDuty = -1;             // dernière valeur écrite (évite les réécritures)
};

#endif // SERVOMOTEUR_H
