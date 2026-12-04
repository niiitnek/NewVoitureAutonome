#ifndef TCPSERVEUR_H
#define TCPSERVEUR_H

#include <QTcpServer>
#include <QTcpSocket>
#include <QList>

// Serveur TCP qui accepte PLUSIEURS clients à la fois.
// Ton interface ouvre deux connexions sur le même port 1234
// (clientVoiture et clientStartStop) : il faut donc les garder toutes les deux.
// Trames : une QString par QDataStream (Qt_5_0), comme ton TCPclient.
class TcpServeur : public QObject
{
    Q_OBJECT
public:
    explicit TcpServeur(int port);
    bool estOk() const { return monServeur.isListening(); }   // le port est-il ouvert ?
    int nombreClients() const { return clients.size(); }
    int port() const { return lePort; }

public slots:
    void sendDatas(QString datas);   // envoie à TOUS les clients connectés

private slots:
    void newConnection();

signals:
    void newDatas(QString datas);
    void connecte(QString adresse);  // un client vient de se connecter
    void deconnecte();               // un client vient de partir

private:
    void lire(QTcpSocket *socket);
    void fermer(QTcpSocket *socket);

    QTcpServer monServeur;
    QList<QTcpSocket *> clients;
    int lePort;
};

#endif // TCPSERVEUR_H
