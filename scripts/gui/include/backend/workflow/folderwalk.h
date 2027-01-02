#pragma once
// Recursive file listing that cannot loop through Windows junctions. QDirIterator follows them.
// Same rules as the engine's discovery: symlinked folders are not followed, each folder is listed
// once (real folders first), and a junction back to the root or above it is ignored.
#include <QDir>
#include <QFileInfo>
#include <QSet>
#include <QStringList>
#include <functional>

namespace folderwalk {

// Calls `visit` for every readable file; stops as soon as it returns false. `cancelled` (optional) is
// checked before each folder, so a tree without files can be stopped too.
inline void walk(const QString &root, bool recursive, const std::function<bool(const QFileInfo &)> &visit,
                 const std::function<bool()> &cancelled = {})
{
    const auto identity = [](const QString &path) { return QFileInfo(path).canonicalFilePath().toCaseFolded(); };
    const QString top = identity(root);
    QStringList pending{root}, junctions;
    QSet<QString> listed;
    while (!pending.isEmpty() || !junctions.isEmpty()) {
        if (cancelled && cancelled())
            return;
        const QString dir = pending.isEmpty() ? junctions.takeLast() : pending.takeLast();
        const QFileInfo info(dir);
        const QString key = identity(info.isJunction() ? info.junctionTarget() : dir);
        if (key.isEmpty() || listed.contains(key))
            continue;
        listed.insert(key);
        const QFileInfoList entries =
            QDir(dir).entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::Readable, QDir::Name);
        for (const QFileInfo &e : entries) {
            if (!e.isDir()) {
                if (!visit(e))
                    return;
            } else if (recursive && e.isJunction()) {
                const QString target = identity(e.junctionTarget());
                const QString prefix = target.endsWith(QLatin1Char('/')) ? target : target + QLatin1Char('/');
                if (!target.isEmpty() && target != top && !top.startsWith(prefix))
                    junctions << e.filePath();
            } else if (recursive && !e.isSymLink()) {
                pending << e.filePath();
            }
        }
    }
}

}  // namespace folderwalk
