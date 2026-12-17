#include "protocol.h"
#include <QJsonDocument>
#include <QJsonParseError>
namespace Protocol {
QByteArray encode(const QJsonObject &packet) {
    return QJsonDocument(packet).toJson(QJsonDocument::Compact);
}
bool decode(const QByteArray &data, QJsonObject *packet, QString *error) {
    auto fail = [error](const QString &message) { if (error) *error = message; return false; };
    if (data.isEmpty()) return fail(QStringLiteral("Пустая датаграмма"));
    if (data.size() > kMaxDatagramSize) return fail(QStringLiteral("Превышен лимит датаграммы"));
    QJsonParseError parseError{};
    const auto doc = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError) return fail(parseError.errorString());
    if (!doc.isObject()) return fail(QStringLiteral("Ожидался JSON-объект"));
    *packet = doc.object();
    if (packet->value(QStringLiteral("type")).toString().isEmpty()
        || packet->value(QStringLiteral("id")).toString().isEmpty())
        return fail(QStringLiteral("В пакете отсутствует тип или идентификатор"));
    return true;
}
}
