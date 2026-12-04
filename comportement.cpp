#include "comportement.h"



Comportement::Comportement(std::array<int, 360> &distances, QObject *parent)
    : QObject(parent)   // MODIF : le parent est transmis à QObject
    , distancesLidar(distances)
{

}

void Comportement::process()
{

}
