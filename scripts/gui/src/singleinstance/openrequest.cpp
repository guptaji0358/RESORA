#include "singleinstance/openrequest.h"

#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>

namespace singleinstance {

QByteArray encodeOpenRequest(const QString &absolutePath)
{
    QJsonObject obj;
    obj.insert(QStringLiteral("protocol"), QStringLiteral("resora-open"));
    obj.insert(QStringLiteral("version"), kOpenRequestVersion);
    obj.insert(QStringLiteral("path"), absolutePath);
    return QJsonDocument(obj).toJson(QJsonDocument::Compact) + '\n';
}

QString decodeOpenRequest(const QByteArray &line)
{
    if (line.size() > kMaxRequestBytes)
        return {};
    QByteArray body = line;
    while (!body.isEmpty() && (body.back() == '\n' || body.back() == '\r'))
        body.chop(1);
    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(body, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject())
        return {};
    const QJsonObject obj = doc.object();
    if (obj.value(QStringLiteral("protocol")).toString() != QStringLiteral("resora-open"))
        return {};
    if (obj.value(QStringLiteral("version")).toInt(-1) != kOpenRequestVersion)
        return {};
    const QString path = obj.value(QStringLiteral("path")).toString();
    if (path.isEmpty() || !QFileInfo(path).isAbsolute())
        return {};
    if (!path.endsWith(QStringLiteral(".resora"), Qt::CaseInsensitive))
        return {};
    return path;
}

}  // namespace singleinstance
