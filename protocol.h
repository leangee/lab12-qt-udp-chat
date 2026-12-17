#ifndef PROTOCOL_H
#define PROTOCOL_H
#include <QByteArray>
#include <QJsonObject>
#include <QString>
namespace Protocol {
constexpr quint16 kDiscoveryPort = 45455;
constexpr quint16 kDefaultChatPort = 45454;
constexpr int kMaxDatagramSize = 1400;
QByteArray encode(const QJsonObject &packet);
bool decode(const QByteArray &data, QJsonObject *packet, QString *error = nullptr);
}
#endif
