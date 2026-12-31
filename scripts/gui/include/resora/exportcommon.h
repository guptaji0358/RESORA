#pragma once
// Internal helpers shared by Bundled and Linked export (Qt Core only). Not part of the public API.
#include <QByteArray>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>
#include <functional>

#include "resora/resorawriter.h"

namespace resora::detail {

#ifdef Q_OS_WIN
constexpr Qt::CaseSensitivity kPathCase = Qt::CaseInsensitive;
#else
constexpr Qt::CaseSensitivity kPathCase = Qt::CaseSensitive;
#endif

// Identity of a source file taken during validation.
struct Source
{
    QByteArray sha;  // SHA-256 (raw)
    quint64 size = 0;
    qint64 mtimeMs = 0;
};

QString num(int index);                       // 0-based index -> "0001"
QByteArray toJson(const QJsonObject &o);      // compact UTF-8 JSON
QJsonObject withSchema(QJsonObject o);        // adds schema_version 1 when missing

// Streams the file once (read-only, 1 MiB chunks): size + SHA-256. `keepGoing(bytes)` is polled per
// chunk; returning false aborts with an empty `why`.
bool hashFile(const QString &path, Source *out, QString *why, const std::function<bool(quint64)> &keepGoing);

// True when an existing destination has the bytes of one of the sources. Catches a source reached through
// another spelling (UNC alias, mapped drive) that a path comparison misses.
bool isSourceContent(const QString &target, const QList<Source> &sources);

// True when the path is still a regular file with the recorded size and mtime.
bool sameSource(const QString &path, const Source &s);

// Call after trying to remove `tmp`: a sentence naming what is still there (`tmp` or the writer's
// `tmp.XXXXXX`), or saying the folder is unreachable. Empty when nothing is left. Deletes nothing.
QString leftoverNote(const QString &tmp);

// Names of the files an interrupted export of `target` left beside it: "<name>.<8 hex>.tmp" (a finished
// new or previous export) and "<name>.<8 hex>.tmp.XXXXXX" (the writer's partial file), in that order.
// Lists only; nothing is opened, renamed or deleted.
QStringList exportLeftovers(const QString &target);

// Warning naming (a bounded number of) the `names` from exportLeftovers that still exist; empty when none.
QString earlierLeftoverNote(const QString &target, const QStringList &names);

// Adds a JSON resource and records it in the manifest inventory. False => writer refused the id.
bool addJsonResource(Writer &w, QJsonArray &inventory, const QString &id, const QJsonObject &o);

// The mode-independent dashboard resources: layout, charts, analytics, config. Both export modes call
// this so the same input yields byte-identical common resources.
bool addCommonResources(Writer &w, QJsonArray &inventory, const QJsonObject &layout, const QJsonArray &charts,
                        const QJsonObject &analytics, int engineProtocol, const QJsonObject &config);

}  // namespace resora::detail
