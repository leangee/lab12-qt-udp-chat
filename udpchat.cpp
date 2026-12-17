#include "udpchat.h"
#include "protocol.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkInterface>
#include <QUuid>
UdpChat::UdpChat(QObject *parent) : QObject(parent), m_id(QUuid::createUuid().toString(QUuid::WithoutBraces)), m_name(QStringLiteral("Участник-%1").arg(m_id.left(6))) {
    m_discovery = new QUdpSocket(this);
    m_chat = new QUdpSocket(this);
    connect(m_discovery, &QUdpSocket::readyRead, this, &UdpChat::readDiscovery);
    connect(m_chat, &QUdpSocket::readyRead, this, &UdpChat::readChat);
    connect(&m_announceTimer, &QTimer::timeout, this, &UdpChat::discover);
    m_announceTimer.setInterval(5000);
}
bool UdpChat::start(quint16 chatPort, QString *error) {
    if (!m_discovery->bind(QHostAddress::AnyIPv4, Protocol::kDiscoveryPort,
                           QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint)) {
        if (error) *error = QStringLiteral("Не удалось открыть порт обнаружения %1: %2").arg(Protocol::kDiscoveryPort).arg(m_discovery->errorString());
        return false;
    }
    if (!m_chat->bind(QHostAddress::AnyIPv4, chatPort, QUdpSocket::DontShareAddress)) {
        if (error) *error = QStringLiteral("Не удалось открыть порт чата: %1").arg(m_chat->errorString());
        return false;
    }
    m_announceTimer.start();
    discover();
    emit logLine(QStringLiteral("Чат запущен. Порт: %1, ID: %2").arg(m_chat->localPort()).arg(m_id));
    return true;
}
quint16 UdpChat::chatPort() const { return m_chat->localPort(); }
QString UdpChat::instanceId() const { return m_id; }
void UdpChat::sendPacket(QUdpSocket *socket, const QHostAddress &address, quint16 port, const QJsonObject &packet) {
    const QByteArray data = Protocol::encode(packet);
    if (data.size() > Protocol::kMaxDatagramSize) { emit logLine(QStringLiteral("Пакет слишком большой")); return; }
    if (socket->writeDatagram(data, address, port) < 0) emit logLine(QStringLiteral("Ошибка отправки: %1").arg(socket->errorString()));
}
void UdpChat::discover() {
    QJsonObject packet{{"type","hello"},{"id",m_id},{"name",m_name},{"port",int(chatPort())}};
    sendPacket(m_discovery, QHostAddress::Broadcast, Protocol::kDiscoveryPort, packet);
    for (const auto &iface : QNetworkInterface::allInterfaces()) {
        if (!(iface.flags() & QNetworkInterface::IsUp) || !(iface.flags() & QNetworkInterface::IsRunning)
            || (iface.flags() & QNetworkInterface::IsLoopBack)) continue;
        for (const auto &entry : iface.addressEntries()) {
            if (entry.ip().protocol() == QAbstractSocket::IPv4Protocol && !entry.broadcast().isNull())
                sendPacket(m_discovery, entry.broadcast(), Protocol::kDiscoveryPort, packet);
        }
    }
}
bool UdpChat::sendMessage(const QHostAddress &address, quint16 port, const QString &text, QString *error) {
    const QString body = text.trimmed();
    if (body.isEmpty()) { if (error) *error = QStringLiteral("Введите сообщение"); return false; }
    const QString messageId=QUuid::createUuid().toString(QUuid::WithoutBraces);
    QJsonObject packet{{"type","message"},{"id",m_id},{"messageId",messageId},
                       {"name",m_name},{"text",body}};
    const QByteArray data = Protocol::encode(packet);
    if (data.size() > Protocol::kMaxDatagramSize) { if (error) *error = QStringLiteral("Сообщение превышает %1 байт").arg(Protocol::kMaxDatagramSize); return false; }
    if (m_chat->writeDatagram(data, address, port) < 0) { if (error) *error = m_chat->errorString(); return false; }
    m_pendingAcks.insert(messageId, qMakePair(address, port));
    QTimer::singleShot(3000, this, [this, messageId] {
        if (m_pendingAcks.remove(messageId) > 0)
            emit logLine(QStringLiteral("Нет подтверждения доставки для сообщения %1").arg(messageId));
    });
    emit messageReceived(m_id, QStringLiteral("Я"), body);
    return true;
}
void UdpChat::readDiscovery() {
    while (m_discovery->hasPendingDatagrams()) {
        QByteArray data(int(m_discovery->pendingDatagramSize()), Qt::Uninitialized);
        QHostAddress sender; quint16 senderPort=0;
        const qint64 size=m_discovery->readDatagram(data.data(),data.size(),&sender,&senderPort);
        if (size<0) { emit logLine(m_discovery->errorString()); continue; }
        data.resize(int(size));
        QJsonObject packet; QString error;
        if (!Protocol::decode(data,&packet,&error)) { emit logLine(QStringLiteral("Отклонён пакет: %1").arg(error)); continue; }
        if (packet.value("type").toString()!="hello" || packet.value("id").toString()==m_id) continue;
        const int port=packet.value("port").toInt();
        if (port<1 || port>65535) continue;
        QJsonObject reply{{"type","peer"},{"id",m_id},{"name",m_name},{"port",int(chatPort())}};
        sendPacket(m_discovery,sender,Protocol::kDiscoveryPort,reply);
        emit peerFound(packet.value("id").toString(),packet.value("name").toString(),sender,quint16(port));
    }
}
void UdpChat::readChat() {
    while (m_chat->hasPendingDatagrams()) {
        QByteArray data(int(m_chat->pendingDatagramSize()),Qt::Uninitialized);
        QHostAddress sender; quint16 senderPort=0;
        const qint64 size=m_chat->readDatagram(data.data(),data.size(),&sender,&senderPort);
        if(size<0){emit logLine(m_chat->errorString());continue;}
        data.resize(int(size));
        QJsonObject packet; QString error;
        if(!Protocol::decode(data,&packet,&error)){emit logLine(QStringLiteral("Отклонено сообщение: %1").arg(error));continue;}
        const QString type=packet.value("type").toString();
        if(type=="peer") {
            const int port=packet.value("port").toInt();
            if(port>0 && port<=65535 && packet.value("id").toString()!=m_id)
                emit peerFound(packet.value("id").toString(),packet.value("name").toString(),sender,quint16(port));
        } else if(type=="ack") {
            const QString acknowledged=packet.value("messageId").toString();
            if(m_pendingAcks.remove(acknowledged)>0) emit logLine(QStringLiteral("Получено подтверждение доставки: %1").arg(acknowledged));
        } else if(type=="message") {
            const QString msgId=packet.value("messageId").toString();
            if(msgId.isEmpty()) continue;
            QJsonObject ack{{"type","ack"},{"id",m_id},{"messageId",msgId}};
            sendPacket(m_chat,sender,senderPort,ack);
            if(m_seenMessages.contains(msgId)) continue;
            m_seenMessages.insert(msgId);
            if(m_seenMessages.size()>500) m_seenMessages.clear();
            emit messageReceived(packet.value("id").toString(),packet.value("name").toString(),packet.value("text").toString());
        }
    }
}
