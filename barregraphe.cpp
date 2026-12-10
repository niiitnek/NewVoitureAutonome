#include "barregraphe.h"
#include <QtGlobal>

static const unsigned char IODIR = 0x00;
static const unsigned char OLAT  = 0x0A;

Barregraphe::Barregraphe(int bus, unsigned char adresse, bool ledActiveAHaut)
    : puce(bus, adresse), actifHaut(ledActiveAHaut)
{
    // Les 8 broches en sortie, LED éteintes d'abord
    ok = puce.writeRegister(OLAT, actifHaut ? 0x00 : 0xFF)
      && puce.writeRegister(IODIR, 0x00);
}

bool Barregraphe::motifBrut(unsigned char octet)
{
    return puce.writeRegister(OLAT, octet);
}

bool Barregraphe::motif(unsigned char leds)
{
    return motifBrut(actifHaut ? leds : (unsigned char)~leds);
}

bool Barregraphe::niveau(int n)
{
    n = qBound(0, n, 8);
    return motif((unsigned char)((1 << n) - 1));
}
