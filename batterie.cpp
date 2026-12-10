#include "batterie.h"

Batterie::Batterie(int bus, unsigned char adresse, int periodeMs, int nombreMoyenne)
    : adc(bus, adresse), nombre(nombreMoyenne)
{
    connect(&timer, &QTimer::timeout, this, &Batterie::mesurer);
    timer.start(periodeMs);
    mesurer();   // une première valeur tout de suite
}

double Batterie::lireInstantanee()
{
    unsigned char d[2] = {0, 0};
    if (!adc.readBytes(d, 2)) return -1;
    int brut = ((d[0] << 8) | d[1]) >> 2;   // 10 bits utiles
    return brut / 1023.0 * 3.3 * (10.0 + 18.0) / 10.0;
}

void Batterie::mesurer()
{
    instant = lireInstantanee();
    if (instant < 0) return;   // lecture ratée : on garde la moyenne précédente
    dernieres.append(instant);
    while (dernieres.size() > nombre) dernieres.removeFirst();
    double somme = 0;
    for (double x : dernieres) somme += x;
    moyenne = somme / dernieres.size();
    emit nouvelleTension(moyenne);
}
