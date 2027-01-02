#include <QDialog>
#include <QImage>
#include <QListWidget>
#include <QSignalSpy>
#include <QTimer>
#include <QImageReader>
#include <QBuffer>
#include <QProcess>
#include <QJsonArray>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

#include "backend/features/comparison.h"
#include "backend/features/previewloader.h"
#include "widgets/comparison/comparisonviewer.h"
#include "widgets/comparison/comparisonworkspace.h"

namespace {
QJsonObject props(const QString &name, int w, int h, qint64 bytes, bool withDpi, bool withIcc = false)
{
    const double ar = double(w) / h;
    QJsonObject color{{"mode", "RGB"}, {"mode_name", "RGB"}, {"channels", 3}, {"bits_per_channel", 8}, {"has_alpha", false}};
    color["icc_profile"] = withIcc ? QJsonValue(QJsonObject{{"description", "sRGB"}, {"size", 3144}}) : QJsonValue();
    return QJsonObject{{"path", "C:/x/" + name}, {"name", name}, {"status", "ok"}, {"error", QJsonValue()},
                       {"file_size", bytes}, {"format", "PNG"}, {"warnings", QJsonArray()}, {"layout", w >= h ? "landscape" : "portrait"},
                       {"aspect_ratio", ar}, {"aspect_label", ar > 1.7 && ar < 1.8 ? "16:9" : "other"},
                       {"megapixels", double(w) * h / 1e6}, {"resolution", "x"}, {"color", color},
                       {"dpi", withDpi ? QJsonValue(QJsonObject{{"x", 72.0}, {"y", 72.0}, {"source", "file header"}}) : QJsonValue()},
                       {"exif", QJsonObject{{"available", false}, {"fields", QJsonArray()}, {"gps_present", false}, {"orientation", QJsonValue()}}},
                       {"frames", QJsonValue()},
                       {"dimensions", QJsonObject{{"stored_width", w}, {"stored_height", h}, {"width", w}, {"height", h},
                                                  {"orientation_tag", QJsonValue()}, {"orientation_label", QJsonValue()}, {"exif_rotated", false}}}};
}

const CompareRow *row(const Comparison &c, const QString &label)
{
    for (const CompareRow &r : c.rows)
        if (r.label == label)
            return &r;
    return nullptr;
}

QString makePng(const QTemporaryDir &d, const QString &name, int w, int h)
{
    QImage img(w, h, QImage::Format_RGB32);
    img.fill(Qt::red);
    const QString p = d.filePath(name);
    img.save(p);
    return p;
}
}  // namespace

class TstComparison : public QObject
{
    Q_OBJECT
private slots:
    void differentDimensionsAndAspect()
    {
        const Comparison c = ComparisonModel::compare(props("a.png", 1920, 1080, 1000, true), props("b.png", 1000, 1000, 4000, true));
        QVERIFY(c.complete);
        QVERIFY(row(c, "Displayed size")->differs);
        QVERIFY(row(c, "Aspect ratio")->differs);
        QVERIFY(row(c, "File size")->differs);
        QVERIFY(!row(c, "Format")->differs);
        QVERIFY(c.insights.join(' ').contains("a.png has the greater pixel count"));
        QVERIFY(c.insights.join(' ').contains("b.png has the larger file"));
        QVERIFY(c.insights.join(' ').contains("-920"));  // width difference, right minus left
        QVERIFY(c.insights.last().contains("not the same as better quality"));
    }
    void equalImagesHaveNoDifferences()
    {
        const Comparison c = ComparisonModel::compare(props("a.png", 800, 600, 10, false), props("b.png", 800, 600, 10, false));
        QVERIFY(row(c, "Displayed size") && !row(c, "Displayed size")->differs);
        QVERIFY(c.insights.join(' ').contains("same pixel count"));
    }
    void missingMetadataIsNotZeroNorADifference()
    {
        const Comparison both = ComparisonModel::compare(props("a.png", 10, 10, 5, false), props("b.png", 10, 10, 5, false));
        const CompareRow *dpi = row(both, "DPI / PPI");
        QVERIFY(dpi);
        QVERIFY(!dpi->leftAvailable && !dpi->rightAvailable);
        QVERIFY(!dpi->differs);
        QCOMPARE(dpi->left, PropertiesModel::unavailableText());
        const Comparison one = ComparisonModel::compare(props("a.png", 10, 10, 5, true, true), props("b.png", 10, 10, 5, false));
        QVERIFY(row(one, "DPI / PPI")->differs);
        QVERIFY(row(one, "Color profile")->differs);
        QVERIFY(!row(one, "DPI / PPI")->rightAvailable);
        QVERIFY(row(one, "DPI / PPI")->right != "0");
    }
    void unreadableSideGivesNoComparison()
    {
        QJsonObject bad{{"path", "x.png"}, {"name", "x.png"}, {"status", "corrupted"}, {"error", "truncated"}};
        const Comparison c = ComparisonModel::compare(props("a.png", 10, 10, 5, false), bad);
        QVERIFY(!c.complete);
        QVERIFY(c.rows.isEmpty());
        QVERIFY(c.insights.isEmpty());
    }
    void percent()
    {
        QCOMPARE(ComparisonModel::percentChange(100, 125), QString("+25.0%"));
        QCOMPARE(ComparisonModel::percentChange(100, 50), QString("-50.0%"));
        QVERIFY(ComparisonModel::percentChange(0, 5).isEmpty());
    }

    void previewLoaderValidDownscaledAndBad()
    {
        QTemporaryDir dir;
        const QString big = makePng(dir, "big.png", 800, 400);
        PreviewResult r = PreviewLoader::load(big);
        QVERIFY(r.ok());
        QCOMPARE(r.fullSize, QSize(800, 400));
        QVERIFY(!r.downscaled);
        r = PreviewLoader::load(big, 100);
        QVERIFY(r.ok());
        QVERIFY(r.downscaled);
        QCOMPARE(r.fullSize, QSize(800, 400));  // original size still reported
        QCOMPARE(r.image.width(), 100);
        QCOMPARE(r.image.height(), 50);

        QFile junk(dir.filePath("junk.png"));
        QVERIFY(junk.open(QIODevice::WriteOnly));
        junk.write("this is not a png");
        junk.close();
        QVERIFY(!PreviewLoader::load(junk.fileName()).ok());
        QVERIFY(!PreviewLoader::load(junk.fileName()).error.isEmpty());
        QVERIFY(!PreviewLoader::load(dir.filePath("missing.png")).ok());
    }

    void previewLoaderReportsRotatedSize()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("rotated.jpg");
        QImage stored(800, 400, QImage::Format_RGB32);
        stored.fill(Qt::red);
        QByteArray jpeg;
        QBuffer buffer(&jpeg);
        QVERIFY(buffer.open(QIODevice::WriteOnly) && stored.save(&buffer, "jpg"));
        // Splice in an EXIF block (orientation 6) by hand: QImageWriter would rotate the pixels instead.
        jpeg.insert(2, QByteArray::fromHex("ffe10022457869660000" "4d4d002a00000008" "0001"
                                           "011200030000000100060000" "00000000"));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(jpeg);
        file.close();
        QImageReader header(path);
        QCOMPARE(header.transformation(), QImageIOHandler::TransformationRotate90);  // stored rotated by tag only
        QCOMPARE(header.size(), QSize(800, 400));

        for (const int maxEdge : {PreviewLoader::kDefaultMaxEdge, 100}) {
            const PreviewResult r = PreviewLoader::load(path, maxEdge);
            QVERIFY(r.ok());
            QCOMPARE(r.fullSize, QSize(400, 800));
            QVERIFY(r.image.height() > r.image.width());
        }
    }

    void paneFitZoomPanReset()
    {
        ImagePane pane;
        pane.resize(424, 224);
        pane.setPreview(QImage(800, 400, QImage::Format_RGB32), QSize(800, 400));
        QVERIFY(pane.isFit());
        QVERIFY(qFuzzyCompare(pane.zoom(), 0.5));  // (424-24)/800, aspect preserved by one scale
        pane.zoomBy(2.0, QPointF(212, 112));
        QVERIFY(!pane.isFit());
        QVERIFY(qFuzzyCompare(pane.zoom(), 1.0));
        pane.panBy(QPointF(30, 10));
        QCOMPARE(pane.pan(), QPointF(30, 10));
        pane.actualSize();
        QVERIFY(qFuzzyCompare(pane.zoom(), 1.0));
        QCOMPARE(pane.pan(), QPointF());
        pane.fit();
        QVERIFY(pane.isFit());
        QVERIFY(qFuzzyCompare(pane.zoom(), 0.5));
    }

    void synchronizedAndIndependentZoom()
    {
        ComparisonViewer v;
        v.resize(900, 300);
        v.left()->setPreview(QImage(800, 400, QImage::Format_RGB32), QSize(800, 400));
        v.right()->setPreview(QImage(400, 800, QImage::Format_RGB32), QSize(400, 800));
        const double r0 = v.right()->zoom();
        v.left()->zoomBy(2.0, QPointF(10, 10));
        QVERIFY(qFuzzyCompare(v.right()->zoom(), r0 * 2.0));  // synced, ratio kept
        const QPointF rightBefore = v.right()->pan();
        v.left()->panBy(QPointF(15, 5));
        QCOMPARE(v.right()->pan() - rightBefore, QPointF(15, 5));  // same screen distance

        v.setSyncZoom(false);
        v.setSyncPan(false);
        const double r1 = v.right()->zoom();
        const QPointF p1 = v.right()->pan();
        v.left()->zoomBy(1.5, QPointF(10, 10));
        v.left()->panBy(QPointF(5, 5));
        QVERIFY(qFuzzyCompare(v.right()->zoom(), r1));
        QCOMPARE(v.right()->pan(), p1);

        v.fitBoth();
        QVERIFY(v.left()->isFit() && v.right()->isFit());
        v.actualSizeBoth();
        QVERIFY(qFuzzyCompare(v.left()->zoom(), 1.0) && qFuzzyCompare(v.right()->zoom(), 1.0));
        v.resetView();
        QVERIFY(v.left()->isFit() && v.right()->isFit());
    }

    void workspaceSelectionReplaceSwapClear()
    {
        QTemporaryDir dir;
        const QString a = QDir::toNativeSeparators(makePng(dir, "a.png", 64, 32));
        const QString b = QDir::toNativeSeparators(makePng(dir, "b.png", 20, 40));
        const QString c = QDir::toNativeSeparators(makePng(dir, "c.png", 10, 10));
        QFile txt(dir.filePath("notes.txt"));
        QVERIFY(txt.open(QIODevice::WriteOnly));
        txt.close();
        QFile junk(dir.filePath("junk.png"));
        QVERIFY(junk.open(QIODevice::WriteOnly));
        junk.write("garbage");
        junk.close();

        ComparisonWorkspace w;
        w.resize(1100, 800);
        QVERIFY(w.setImage(ComparisonWorkspace::Left, a).isEmpty());
        QVERIFY(w.setImage(ComparisonWorkspace::Right, b).isEmpty());
        QVERIFY(w.hasBoth());
        QTRY_VERIFY_WITH_TIMEOUT(w.viewer()->left()->hasImage() && w.viewer()->right()->hasImage(), 10000);
        QCOMPARE(w.viewer()->left()->fullSize(), QSize(64, 32));
        QCOMPARE(w.viewer()->right()->fullSize(), QSize(20, 40));  // different aspect, not stretched

        // Rejected files leave the slot untouched.
        QVERIFY(!w.setImage(ComparisonWorkspace::Left, txt.fileName()).isEmpty());
        QVERIFY(!w.setImage(ComparisonWorkspace::Left, dir.filePath("nope.png")).isEmpty());
        QCOMPARE(w.path(ComparisonWorkspace::Left), a);

        w.swapImages();
        QCOMPARE(w.path(ComparisonWorkspace::Left), b);
        QCOMPARE(w.path(ComparisonWorkspace::Right), a);
        QTRY_COMPARE_WITH_TIMEOUT(w.viewer()->left()->fullSize(), QSize(20, 40), 5000);

        QVERIFY(w.setImage(ComparisonWorkspace::Right, c).isEmpty());  // replace one side only
        QCOMPARE(w.path(ComparisonWorkspace::Left), b);
        QTRY_COMPARE_WITH_TIMEOUT(w.viewer()->right()->fullSize(), QSize(10, 10), 5000);

        // Corrupted file: accepted, reported in the pane, never crashes.
        QVERIFY(w.setImage(ComparisonWorkspace::Right, QDir::toNativeSeparators(junk.fileName())).isEmpty());
        QTRY_VERIFY_WITH_TIMEOUT(!w.viewer()->right()->hasImage() && !w.isBusy(), 20000);

        w.clearImage(ComparisonWorkspace::Left);
        QVERIFY(w.path(ComparisonWorkspace::Left).isEmpty());
        QVERIFY(!w.viewer()->left()->hasImage());
        QVERIFY(w.setImage(ComparisonWorkspace::Left, c).isEmpty());  // select another
        QTRY_VERIFY_WITH_TIMEOUT(!w.isBusy(), 20000);
    }
    void reselectingAnImageWhileItsMetadataIsCancellingStillLoadsIt()
    {
        QTemporaryDir d;
        const QString a = makePng(d, "a.png", 64, 32), b = makePng(d, "b.png", 20, 40), c = makePng(d, "c.png", 8, 8);
        ComparisonWorkspace w;
        QVERIFY(w.setImage(ComparisonWorkspace::Right, c).isEmpty());
        QVERIFY(w.setImage(ComparisonWorkspace::Left, a).isEmpty());
        QVERIFY(w.setImage(ComparisonWorkspace::Left, b).isEmpty());  // cancels a's metadata job
        QVERIFY(w.setImage(ComparisonWorkspace::Left, a).isEmpty());  // before it has finished
        QTRY_VERIFY_WITH_TIMEOUT(!w.isBusy(), 20000);
        QVERIFY(w.comparison().complete);
    }
#ifdef Q_OS_WIN
    void collectionWalkDoesNotFollowJunctions()
    {
        QTemporaryDir d;
        makePng(d, "a.png", 4, 4);
        QVERIFY(QDir(d.path()).mkdir("sub"));
        makePng(d, "sub/b.png", 4, 4);
        const QStringList links{d.filePath("self1"), d.filePath("self2")};
        for (const QString &link : links)
            QCOMPARE(QProcess::execute("cmd", {"/c", "mklink", "/J", QDir::toNativeSeparators(link),
                                               QDir::toNativeSeparators(d.path())}), 0);
        ImportSelection sel;
        sel.kind = ImportSelection::Folder;
        sel.folder = d.path();
        ComparisonWorkspace w;
        w.setCollection(sel, true);
        CollectionListJob job;
        QSignalSpy done(&job, &CollectionListJob::finished);
        QVERIFY(job.start(sel, true));
        QVERIFY(done.wait(10000));
        const int found = done.first().first().toStringList().size();
        for (const QString &link : links)
            QVERIFY(QDir().rmdir(link));  // removes the link only
        QCOMPARE(found, 2);
    }
#endif
    // The folder is listed off the GUI thread: the picker is back at once with an empty list.
    void collectionPickerListsWithoutBlocking()
    {
        QTemporaryDir d;
        makePng(d, "a.png", 4, 4);
        makePng(d, "b.png", 4, 4);
        ImportSelection sel;
        sel.kind = ImportSelection::Folder;
        sel.folder = d.path();
        ComparisonWorkspace w;
        w.setCollection(sel, true);
        const auto picker = [&w] { return w.findChild<QDialog *>("collectionPicker"); };
        // A blocking (exec) picker is closed here so that this fails instead of hanging.
        QTimer::singleShot(3000, &w, [] {
            if (auto *modal = qobject_cast<QDialog *>(QApplication::activeModalWidget()))
                modal->reject();
        });
        w.replaceFromCollection(ComparisonWorkspace::Left);
        QVERIFY(picker());
        auto *list = picker()->findChild<QListWidget *>();
        QCOMPARE(list->count(), 0);
        QTRY_COMPARE_WITH_TIMEOUT(list->count(), 2, 10000);
        // The list stays usable after the job is gone.
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(w.findChildren<CollectionListJob *>().isEmpty());
        list->setCurrentRow(1);
        picker()->accept();
        QCOMPARE(QFileInfo(w.path(ComparisonWorkspace::Left)).fileName(), QString("b.png"));
        QTRY_VERIFY_WITH_TIMEOUT(!w.isBusy(), 20000);
    }
    void collectionListingStopsAndDropsStaleResults()
    {
        QTemporaryDir d;
        makePng(d, "a.png", 4, 4);
        ImportSelection sel;
        sel.kind = ImportSelection::Folder;
        sel.folder = d.path();

        CollectionListJob job;
        QSignalSpy done(&job, &CollectionListJob::finished);
        QVERIFY(job.start(sel, true));
        job.cancel();  // before delivery
        QVERIFY(done.wait(10000));
        QVERIFY(done.first().first().toStringList().isEmpty());

        auto *w = new ComparisonWorkspace;
        w->setCollection(sel, true);
        w->replaceFromCollection(ComparisonWorkspace::Left);
        QPointer<QDialog> dlg = w->findChild<QDialog *>("collectionPicker");
        QVERIFY(dlg);
        w->setCollection(sel, false);  // another import: the open picker is stale
        QTRY_VERIFY(!dlg);
        QVERIFY(w->path(ComparisonWorkspace::Left).isEmpty());

        w->replaceFromCollection(ComparisonWorkspace::Left);
        dlg = w->findChild<QDialog *>("collectionPicker");
        delete w;  // while listing
        QVERIFY(!dlg);
        QTest::qWait(100);  // a late delivery must not reach anything destroyed
    }
};

QTEST_MAIN(TstComparison)
#include "tst_comparison.moc"
