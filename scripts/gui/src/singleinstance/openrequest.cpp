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

QByteArray encodeActivateRequest()
{
    QJsonObject obj;
    obj.insert(QStringLiteral("protocol"), QStringLiteral("resora-open"));
    obj.insert(QStringLiteral("version"), kOpenRequestVersion);
    obj.insert(QStringLiteral("activate"), true);
    return QJsonDocument(obj).toJson(QJsonDocument::Compact) + '\n';
}

// Parses the envelope shared by both request kinds; returns false on any problem.
static bool parseEnvelope(const QByteArray &line, QJsonObject *out)
{
    if (line.size() > kMaxRequestBytes)
        return false;
    QByteArray body = line;
    while (!body.isEmpty() && (body.back() == '\n' || body.back() == '\r'))
        body.chop(1);
    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(body, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject())
        return false;
    const QJsonObject obj = doc.object();
    if (obj.value(QStringLiteral("protocol")).toString() != QStringLiteral("resora-open"))
        return false;
    if (obj.value(QStringLiteral("version")).toInt(-1) != kOpenRequestVersion)
        return false;
    *out = obj;
    return true;
}

bool decodeActivateRequest(const QByteArray &line)
{
    QJsonObject obj;
    return parseEnvelope(line, &obj) && obj.value(QStringLiteral("activate")).toBool(false);
}

QString decodeOpenRequest(const QByteArray &line)
{
    QJsonObject obj;
    if (!parseEnvelope(line, &obj) || obj.contains(QStringLiteral("activate")))
        return {};
    const QString path = obj.value(QStringLiteral("path")).toString();
    if (path.isEmpty() || !QFileInfo(path).isAbsolute())
        return {};
    if (!path.endsWith(QStringLiteral(".resora"), Qt::CaseInsensitive))
        return {};
    return path;
}

}  // namespace singleinstance
