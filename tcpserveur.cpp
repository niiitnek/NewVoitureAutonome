#include "tcpserveur.h"
#include <QDataStream>

TcpServeur::TcpServeur(int port) : lePort(port)
{
    connect(&monServeur, &QTcpServer::newConnection, this, &TcpServeur::newConnection);
    monServeur.listen(QHostAddress::Any, port);
}

void TcpServeur::newConnection()
{
    while (monServeur.hasPendingConnections()) {
        QTcpSocket *socket = monServeur.nextPendingConnection();
        clients << socket;
        connect(socket, &QTcpSocket::readyRead,    this, [this, socket] { lire(socket); });
        connect(socket, &QTcpSocket::disconnected, this, [this, socket] { fermer(socket); });
        emit connecte(socket->peerAddress().toString());
    }
}

// Le client est parti (interface fermée, wifi, câble...)
void TcpServeur::fermer(QTcpSocket *socket)
{
    if (!clients.removeOne(socket)) return;
    disconnect(socket, nullptr, this, nullptr);
    socket->deleteLater();
    emit deconnecte();
}

void TcpServeur::sendDatas(QString datas)
{
    QByteArray block;
    QDataStream out(&block, QIODevice::WriteOnly);
    out.setVersion(QDataStream::Qt_5_0);
    out << datas;                         // longueur, puis caractères
    for (QTcpSocket *socket : clients) socket->write(block);
}

void TcpServeur::lire(QTcpSocket *socket)
{
    QDataStream in(socket);
    in.setVersion(QDataStream::Qt_5_0);
    while (true) {                        // plusieurs trames peuvent arriver d'un coup
        in.startTransaction();
        QString datas;
        in >> datas;
        if (!in.commitTransaction()) return;   // trame incomplète : on attend la suite
        emit newDatas(datas);
    }
}
