#ifndef UDPCHAT_H
#define UDPCHAT_H
#include <QObject>
#include <QList>
#include <QHostAddress>
#include <QUdpSocket>
#include <QTimer>
#include <QSet>
#include <QHash>
#include <QPair>
#include <QJsonObject>
class UdpChat : public QObject {
    Q_OBJECT
public:
    explicit UdpChat(QObject *parent = nullptr);
    bool start(quint16 chatPort = 0, QString *error = nullptr);
    quint16 chatPort() const;
    QString instanceId() const;
    void discover();
    bool sendMessage(const QHostAddress &address, quint16 port, const QString &text, QString *error = nullptr);
signals:
    void peerFound(const QString &id, const QString &name, const QHostAddress &address, quint16 port);
    void messageReceived(const QString &id, const QString &name, const QString &text);
    void logLine(const QString &line);
private slots:
    void readDiscovery();
    void readChat();
private:
    void sendPacket(QUdpSocket *socket, const QHostAddress &address, quint16 port, const QJsonObject &packet);
    QUdpSocket *m_discovery = nullptr;
    QUdpSocket *m_chat = nullptr;
    QTimer m_announceTimer;
    QString m_id;
    QString m_name;
    QSet<QString> m_seenMessages;
    QHash<QString, QPair<QHostAddress, quint16>> m_pendingAcks;
};
#endif
