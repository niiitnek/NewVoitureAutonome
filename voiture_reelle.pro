QT += core network
QT -= gui
CONFIG += c++17 console
CONFIG -= app_bundle

SOURCES += \
    main.cpp \
    tcpserveur.cpp \
    materiel.cpp \
    materielreel.cpp \
    qi2cdevice.cpp \
    motordrivermd04.cpp \
    servomoteur.cpp \
    rplidar.cpp \
    comportement.cpp \
    eviterobstacles.cpp \
    correcteur.cpp \
    correcteurproportionnel.cpp \
    correcteurpid.cpp \
    suivrecouloir.cpp \
    tfmini.cpp \
    batterie.cpp \
    barregraphe.cpp

HEADERS += \
    reglages.h \
    tcpserveur.h \
    materiel.h \
    materielreel.h \
    qi2cdevice.h \
    motordrivermd04.h \
    servomoteur.h \
    rplidar.h \
    comportement.h \
    eviterobstacles.h \
    correcteur.h \
    correcteurproportionnel.h \
    correcteurpid.h \
    suivrecouloir.h \
    tfmini.h \
    batterie.h \
    barregraphe.h

# RPLidar (chemins donnés par le wiki, pour la chaîne de compilation de l'IUT)
unix:!macx: LIBS += -L/opt/electronique/pi4TpInfo/sysroot/rplidar/rplidar_sdk/output/Linux/Release/ -lsl_lidar_sdk
INCLUDEPATH += /opt/electronique/pi4TpInfo/sysroot/rplidar/rplidar_sdk/sdk/include
INCLUDEPATH += /opt/electronique/pi4TpInfo/sysroot/rplidar/rplidar_sdk/sdk/src
DEPENDPATH += /opt/electronique/pi4TpInfo/sysroot/rplidar/rplidar_sdk/sdk/include
unix:!macx: PRE_TARGETDEPS += /opt/electronique/pi4TpInfo/sysroot/rplidar/rplidar_sdk/output/Linux/Release/libsl_lidar_sdk.a

# Déploiement sur le Pi (même réglage que le projet de l'an dernier)
unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
