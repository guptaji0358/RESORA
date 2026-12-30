#include "resora/bundledexport.h"

#include "resora/destinationfinalizer.h"
#include "resora/exportinternal.h"
#include "resora/exportcommon.h"
#include "resora/resorareader.h"
#include "resora/resorawriter.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QUuid>

namespace resora {

namespace {
using detail::Source;
using detail::hashFile;
using detail::kPathCase;
using detail::num;
using detail::sameSource;

ExportResult fail(ExportError e, const QString &m)
{
    ExportResult r;
    r.error = e;
    r.message = m;
    return r;
}

}  // namespace

QString imageResourceId(int index) { return QStringLiteral("image-") + num(index); }
QString thumbResourceId(int index) { return QStringLiteral("thumb-") + num(index); }
QString imageId(int index) { return QStringLiteral("img-") + num(index); }

ExportResult exportBundled(const BundledExportInput &in, const QString &targetPath, const ExportProgressFn &progress)
{
    return detail::exportBundledWith(in, targetPath, progress, detail::ExportSeams{});
}

namespace detail {

namespace {

ExportResult runBundled(const BundledExportInput &in, const QString &targetPath, const ExportProgressFn &progress,
                        const ExportSeams &seams)
{
    if (targetPath.isEmpty())
        return fail(ExportError::InvalidInput, QStringLiteral("No destination path"));
    if (in.images.size() > 60000)
        return fail(ExportError::InvalidInput, QStringLiteral("Too many images for one container"));
    const QFileInfo targetInfo(targetPath);
    if (!targetInfo.absoluteDir().exists())
        return fail(ExportError::InvalidInput, QStringLiteral("Destination folder does not exist"));
    if (targetInfo.isDir())
        return fail(ExportError::InvalidInput, QStringLiteral("Destination is a folder"));
    const QString targetCanon = QFileInfo(targetInfo.absoluteDir().canonicalPath() + QLatin1Char('/') + targetInfo.fileName()).absoluteFilePath();

    int lastPermille = 0;
    const auto report = [&](ExportProgress::Stage st, quint64 d, quint64 t, int idx) {
        // Stage windows of the overall bar: validate 0-300, write 300-800, verify 800-900, finalize 900, done 1000.
        static constexpr int base[] = {0, 300, 800, 900, 1000};
        static constexpr int span[] = {300, 500, 100, 0, 0};
        const int frac = t > 0 ? int(qMin<quint64>(span[st], quint64(span[st]) * d / t)) : 0;
        lastPermille = qMax(lastPermille, base[st] + frac);
        return !progress || progress({st, d, t, idx, lastPermille});
    };

    // ---- 1. validate sources and take identity (size, mtime, SHA-256), streaming ----
    ExportResult res;
    QList<Source> srcs(in.images.size());
    quint64 total = 0;
    for (int i = 0; i < in.images.size(); ++i) {
        const QFileInfo fi(in.images[i].sourcePath);
        if (in.images[i].sourcePath.isEmpty() || !fi.exists() || !fi.isFile())
            continue;
        total += quint64(qMax<qint64>(0, fi.size()));
    }
    quint64 done = 0;
    for (int i = 0; i < in.images.size(); ++i) {
        const QString &p = in.images[i].sourcePath;
        const QFileInfo fi(p);
        if (p.isEmpty() || !fi.exists()) {
            res.issues.append({i, p, SourceIssue::Missing, QStringLiteral("File not found")});
            continue;
        }
        if (QString::compare(fi.canonicalFilePath(), targetCanon, kPathCase) == 0) {
            return fail(ExportError::InvalidInput, QStringLiteral("The destination is one of the source images: ") + p);
        }
        if (!fi.isFile()) {
            res.issues.append({i, p, SourceIssue::Unreadable, QStringLiteral("Not a regular file")});
            continue;
        }
        srcs[i].mtimeMs = fi.lastModified().toMSecsSinceEpoch();
        QString why;
        bool cancelled = false;
        const bool ok = hashFile(p, &srcs[i], &why, [&](quint64 n) {
            done += n;
            if (!report(ExportProgress::Validating, done, total, i)) {
                cancelled = true;
                return false;
            }
            return true;
        });
        if (cancelled)
            return fail(ExportError::Cancelled, QStringLiteral("Export cancelled"));
        if (!ok)
            res.issues.append({i, p, SourceIssue::Unreadable, QStringLiteral("Cannot read file: ") + why});
    }
    if (!res.issues.isEmpty()) {
        res.error = ExportError::SourceProblem;
        res.message = QStringLiteral("%1 source image(s) cannot be packaged").arg(res.issues.size());
        return res;
    }
    if (detail::isSourceContent(targetPath, srcs))
        return fail(ExportError::InvalidInput, QStringLiteral("The destination is one of the source images"));

    // ---- 2. build the container description ----
    res.documentId = QUuid::createUuid().toString(QUuid::Id128);
    res.imageCount = in.images.size();
    Writer w;
    QJsonArray records, inventory;
    const auto add = [&](const Result &r) { return r.ok(); };
    const auto addJson = [&](const QString &id, const QJsonObject &o) { return detail::addJsonResource(w, inventory, id, o); };
    bool built = true;
    for (int i = 0; i < in.images.size(); ++i) {
        const ExportImage &im = in.images[i];
        QJsonObject rec{{"image_id", imageId(i)},
                        {"name", im.name.isEmpty() ? QFileInfo(im.sourcePath).fileName() : im.name},
                        {"metadata", im.metadata},
                        {"thumbnail", QJsonValue::Null}};
        if (!im.thumbnail.isEmpty()) {
            built = built && add(w.addBytes(thumbResourceId(i), TypeThumbnail, im.thumbnail));
            inventory.append(QJsonObject{{"id", thumbResourceId(i)}, {"type", "thumbnail"}});
            rec["thumbnail"] = thumbResourceId(i);
            if (!im.thumbnailFormat.isEmpty())
                rec["thumbnail_format"] = im.thumbnailFormat;
        }
        built = built && add(w.addFile(imageResourceId(i), TypeImage, im.sourcePath));
        inventory.append(QJsonObject{{"id", imageResourceId(i)}, {"type", "image"}});
        rec["bundled"] = QJsonObject{{"resource", imageResourceId(i)},
                                     {"sha256", QString::fromLatin1(srcs[i].sha.toHex())},
                                     {"size", double(srcs[i].size)}};
        records.append(rec);
        res.imageBytes += srcs[i].size;
    }
    QJsonObject images{{"schema_version", 1}, {"images", records}};
    built = built && detail::addCommonResources(w, inventory, in.layout, in.charts, in.analytics, in.engineProtocol, in.config);
    built = built && addJson(QStringLiteral("images-index"), images);
    inventory.append(QJsonObject{{"id", "manifest"}, {"type", "json"}});
    QJsonObject manifest{{"schema_version", 1},
                         {"format_version", QStringLiteral("%1.%2").arg(kVersionMajor).arg(kVersionMinor)},
                         {"app_version", in.appVersion},
                         {"mode", "bundled"},
                         {"created_utc", QDateTime::currentDateTimeUtc().toString(Qt::ISODate)},
                         {"document_id", res.documentId},
                         {"image_count", in.images.size()},
                         {"source", in.source.isEmpty() ? QJsonValue(QJsonValue::Null) : QJsonValue(in.source)},
                         {"resources", inventory}};
    built = built && addJson(QStringLiteral("manifest"), manifest);
    if (!built)
        return fail(ExportError::InvalidInput, QStringLiteral("Cannot describe the container (resource id or count problem)"));

    // ---- 3. free-space pre-check: container + reserve must fit on the destination volume ----
    // The estimate is a snapshot, not a guarantee: the reserve is only a margin (it also covers the old and
    // new destination coexisting during replacement). To keep a source that grows afterwards from writing
    // past the estimate, the Writer's byte budget is capped at the estimate (see step 4).
    qint64 freeBytes = -1;
    const quint64 estimate = w.containerBytes();
    if (!detail::hasRoomFor(targetInfo.absolutePath(), estimate + seams.reserveBytes, seams, &freeBytes))
        return fail(ExportError::InsufficientStorage,
                    QStringLiteral("Not enough free space on the destination drive: about %1 MiB needed, %2 MiB available")
                        .arg((estimate + seams.reserveBytes) >> 20)
                        .arg(freeBytes >> 20));

    // ---- 4. write to a temporary sibling (Phase 1 Writer streams the images) ----
    const QString tmp = tempSiblingName(targetPath);
    const auto cleanup = [&]() { QFile::remove(tmp); };
    // Budget = the estimate the free-space check was based on (a test capacity may only lower it). An
    // unchanged container is exactly `estimate` bytes, so exceeding it means a source grew after the check.
    detail::WriterLimit::set(w, seams.writeLimit != 0 ? qMin<quint64>(seams.writeLimit, estimate) : estimate);
    detail::WriterLimit::setFault(w, seams.writeFaultCode);
    const Result wr = w.write(tmp, [&](quint64 d, quint64 t) { return report(ExportProgress::Writing, d, t, -1); });
    if (!wr.ok()) {
        cleanup();
        if (wr.error == Error::Cancelled)
            return fail(ExportError::Cancelled, QStringLiteral("Export cancelled"));
        if (wr.error == Error::OutOfSpace) {
            for (int i = 0; i < in.images.size(); ++i)  // budget overrun by a grown source is not a space problem
                if (!sameSource(in.images[i].sourcePath, srcs[i]))
                    res.issues.append({i, in.images[i].sourcePath, SourceIssue::Changed,
                                       QStringLiteral("Source changed while exporting")});
            if (!res.issues.isEmpty()) {
                res.error = ExportError::SourceProblem;
                res.message = QStringLiteral("A source image changed during the export");
                return res;
            }
            return fail(ExportError::InsufficientStorage, wr.message);
        }
        return fail(ExportError::WriteFailed, wr.message + detail::leftoverNote(tmp));
    }
    if (seams.afterWrite)
        seams.afterWrite(tmp);

    // ---- 5. verify: reopen with the Reader, check every resource and every image identity ----
    if (!report(ExportProgress::Verifying, 0, 1, -1)) {
        cleanup();
        return fail(ExportError::Cancelled, QStringLiteral("Export cancelled"));
    }
    {
        Reader rd;
        const Result o = rd.open(tmp);
        if (!o.ok()) {
            rd.close();
            cleanup();
            return fail(ExportError::VerifyFailed,
                        QStringLiteral("Verification failed: ") + o.message + detail::leftoverNote(tmp));
        }
        const int expected = 6 + in.images.size() + [&] { int n = 0; for (const ExportImage &im : in.images) n += im.thumbnail.isEmpty() ? 0 : 1; return n; }();
        bool good = rd.resources().size() == expected;
        for (int i = 0; good && i < in.images.size(); ++i) {
            const ResourceInfo e = rd.info(imageResourceId(i));
            if (e.id.isEmpty() || e.storedLength != srcs[i].size || e.sha256 != srcs[i].sha) {
                res.issues.append({i, in.images[i].sourcePath, SourceIssue::Changed,
                                   QStringLiteral("Source changed while exporting")});
                good = false;
            }
        }
        rd.close();
        if (!good) {
            cleanup();
            if (!res.issues.isEmpty()) {
                res.error = ExportError::SourceProblem;
                res.message = QStringLiteral("A source image changed during the export");
                return res;
            }
            return fail(ExportError::VerifyFailed, QStringLiteral("Verification failed: unexpected resource set"));
        }
    }
    for (int i = 0; i < in.images.size(); ++i)
        if (!sameSource(in.images[i].sourcePath, srcs[i])) {
            cleanup();
            const bool gone = !QFileInfo(in.images[i].sourcePath).isFile();
            res.issues.append({i, in.images[i].sourcePath, gone ? SourceIssue::Missing : SourceIssue::Changed,
                               gone ? QStringLiteral("Source can no longer be reached (moved, deleted or disconnected)")
                                    : QStringLiteral("Source changed while exporting")});
            res.error = ExportError::SourceProblem;
            res.message = gone ? QStringLiteral("A source image could not be reached during the export")
                               : QStringLiteral("A source image changed during the export");
            return res;
        }

    // ---- 6. atomic swap into place ----
    report(ExportProgress::Finalizing, 0, 0, -1);
    const FinalizeResult fin = seams.finalize ? seams.finalize(tmp, targetPath)
                                              : finalizeDestination(tmp, targetPath);  // see destinationfinalizer.h
    if (!fin.ok()) {
        QString message = fin.message;
        if (!fin.keepTemp) {  // uncertain state: the temp may be the only valid copy, never delete it
            cleanup();
            message += detail::leftoverNote(tmp);  // still held or unreachable: name it so it can be removed by hand
        }
        return fail(ExportError::FinalizeFailed, message);
    }
    res.fileBytes = quint64(QFileInfo(targetPath).size());
    res.message = fin.message;  // warning only
    report(ExportProgress::Done, 0, 0, -1);  // 100% only now that the file is in place
    return res;
}

}  // namespace

ExportResult exportBundledWith(const BundledExportInput &in, const QString &targetPath, const ExportProgressFn &progress,
                               const ExportSeams &seams)
{
    // Listed before anything is written, so this export's own files are never reported.
    const QStringList earlier = exportLeftovers(targetPath);
    ExportResult res = runBundled(in, targetPath, progress, seams);
    const QString note = earlierLeftoverNote(targetPath, earlier);
    if (!note.isEmpty())
        res.message += (res.message.isEmpty() ? QString() : QStringLiteral("\n")) + note;
    return res;
}

}  // namespace detail

}  // namespace resora
