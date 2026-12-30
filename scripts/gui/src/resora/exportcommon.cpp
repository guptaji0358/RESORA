#include "resora/exportcommon.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QStorageInfo>

#include "resora/exportseams.h"

#ifdef Q_OS_WIN
#define NOMINMAX
#include <windows.h>
#endif

namespace resora::detail {

bool hasRoomFor(const QString &dir, quint64 needed, const ExportSeams &seams, qint64 *available)
{
    qint64 avail = seams.availableBytes ? seams.availableBytes(dir)
                                        : (QStorageInfo(dir).isValid() ? QStorageInfo(dir).bytesAvailable() : -1);
#ifdef Q_OS_WIN
    ULARGE_INTEGER n{};  // QStorageInfo reports nothing for UNC folders
    if (avail < 0 && !seams.availableBytes
        && GetDiskFreeSpaceExW(QDir::toNativeSeparators(dir).toStdWString().c_str(), &n, nullptr, nullptr))
        avail = qint64(n.QuadPart);
#endif
    if (available)
        *available = avail;
    return avail < 0 || quint64(avail) >= needed;
}

namespace {
constexpr qint64 kChunk = 1 << 20;
}

QString num(int index) { return QStringLiteral("%1").arg(index + 1, 4, 10, QLatin1Char('0')); }

QByteArray toJson(const QJsonObject &o) { return QJsonDocument(o).toJson(QJsonDocument::Compact); }

QJsonObject withSchema(QJsonObject o)
{
    if (!o.contains(QStringLiteral("schema_version")))
        o.insert(QStringLiteral("schema_version"), 1);
    return o;
}

bool hashFile(const QString &path, Source *out, QString *why, const std::function<bool(quint64)> &keepGoing)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        *why = f.errorString();
        return false;
    }
    QCryptographicHash h(QCryptographicHash::Sha256);
    QByteArray buf(int(kChunk), '\0');
    quint64 total = 0;
    for (;;) {
        const qint64 n = f.read(buf.data(), kChunk);
        if (n < 0) {
            *why = f.errorString();
            return false;
        }
        if (n == 0)
            break;
        h.addData(QByteArrayView(buf.constData(), n));
        total += quint64(n);
        if (!keepGoing(quint64(n))) {
            *why = QString();
            return false;
        }
    }
    out->sha = h.result();
    out->size = total;
    return true;
}

bool sameSource(const QString &path, const Source &s)
{
    const QFileInfo fi(path);
    return fi.isFile() && quint64(fi.size()) == s.size && fi.lastModified().toMSecsSinceEpoch() == s.mtimeMs;
}

QString leftoverNote(const QString &tmp)
{
    const QFileInfo fi(tmp);
    const QDir dir = fi.absoluteDir();
    if (!dir.exists())
        return QStringLiteral(". The destination folder can no longer be reached, so a temporary file may remain there: ")
               + QDir::toNativeSeparators(tmp)
               + QStringLiteral(" (its name may have extra letters after \".tmp\")");
    QStringList left;
    for (const QString &name : dir.entryList(QDir::Files | QDir::Hidden))
        if (name.startsWith(fi.fileName(), kPathCase))
            left << QDir::toNativeSeparators(dir.filePath(name));
    return left.isEmpty() ? QString()
                          : QStringLiteral(". A temporary file could not be removed: ") + left.join(QStringLiteral("; "));
}

QStringList exportLeftovers(const QString &target)
{
    const QFileInfo ti(target);
    const QString base = ti.fileName();
    if (base.isEmpty())
        return {};
    static const QRegularExpression suffix(QStringLiteral("\\A\\.[0-9a-f]{8}\\.tmp(\\.[A-Za-z]{6})?\\z"));
    QStringList complete, partial;
    for (const QString &name : ti.absoluteDir().entryList(QDir::Files | QDir::Hidden, QDir::Name)) {
        if (!name.startsWith(base, kPathCase))
            continue;
        const QRegularExpressionMatch m = suffix.match(name.mid(base.size()));
        if (m.hasMatch())
            (m.capturedLength(1) > 0 ? partial : complete) << name;
    }
    return complete + partial;
}

QString earlierLeftoverNote(const QString &target, const QStringList &names)
{
    constexpr int kShown = 5;
    const QDir dir = QFileInfo(target).absoluteDir();
    QStringList left;
    for (const QString &name : names)
        if (QFileInfo::exists(dir.filePath(name)))
            left << name;
    if (left.isEmpty())
        return QString();
    QString list = left.mid(0, kShown).join(QStringLiteral("; "));
    if (left.size() > kShown)
        list += QStringLiteral("; and %1 more").arg(left.size() - kShown);
    return QStringLiteral("Files left by an earlier interrupted export are in %1: %2. A file ending in \".tmp\" may be a "
                          "complete export, possibly the only copy; one with letters after \".tmp\" may be incomplete. "
                          "They were not changed.")
        .arg(QDir::toNativeSeparators(dir.absolutePath()), list);
}

bool isSourceContent(const QString &target, const QList<Source> &sources)
{
    const QFileInfo ti(target);
    if (!ti.isFile())
        return false;
    bool sizeSeen = false;
    for (const Source &s : sources)
        sizeSeen = sizeSeen || s.size == quint64(ti.size());
    Source t;
    QString why;
    if (!sizeSeen || !hashFile(target, &t, &why, [](quint64) { return true; }))
        return false;
    for (const Source &s : sources)
        if (s.size == t.size && s.sha == t.sha)
            return true;
    return false;
}

bool addJsonResource(Writer &w, QJsonArray &inventory, const QString &id, const QJsonObject &o)
{
    inventory.append(QJsonObject{{"id", id}, {"type", "json"}});
    return w.addBytes(id, TypeJson, toJson(o)).ok();
}

bool addCommonResources(Writer &w, QJsonArray &inventory, const QJsonObject &layout, const QJsonArray &charts,
                        const QJsonObject &analytics, int engineProtocol, const QJsonObject &config)
{
    const QJsonObject chartsDoc{{"schema_version", 1}, {"charts", charts}};
    const QJsonObject analyticsDoc{{"schema_version", 1},
                                   {"data", analytics},
                                   {"engine_protocol", engineProtocol < 0 ? QJsonValue(QJsonValue::Null) : QJsonValue(engineProtocol)}};
    return addJsonResource(w, inventory, QStringLiteral("layout"), withSchema(layout))
        && addJsonResource(w, inventory, QStringLiteral("charts"), chartsDoc)
        && addJsonResource(w, inventory, QStringLiteral("analytics"), analyticsDoc)
        && addJsonResource(w, inventory, QStringLiteral("config"), withSchema(config));
}

}  // namespace resora::detail
