// Results half of the Duplicate Finder: statistics, group list, member rows. Read-only actions only.
#include <QApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPointer>
#include <QProcess>
#include <QThreadPool>
#include <QUrl>
#include <QVBoxLayout>

#include "backend/features/previewloader.h"
#include "widgets/comparison/differenceview.h"
#include "widgets/controls/chamferbutton.h"
#include "widgets/duplicates/duplicatefinder.h"
#include "widgets/controls/elidedlabel.h"
#include "widgets/controls/metriccard.h"
#include "ui/theme.h"
#include "ui/uiformat.h"

namespace {
constexpr int kMaxRows = 100;  // members rendered per group (bounded widget count)
constexpr int kThumb = 72;
constexpr int kMaxGroups = 100;  // groups rendered (bounded widget count); the rest is reported as a count
constexpr int kIndent = 24;      // image entries sit indented under their group header

void revealInFolder(const QString &path)
{
    const QString native = QDir::toNativeSeparators(path);
#ifdef Q_OS_WIN
    // Only the path may be quoted: Explorer opens Documents when the whole argument is.
    QProcess explorer;
    explorer.setProgram(QStringLiteral("explorer.exe"));
    explorer.setNativeArguments(QStringLiteral("/select,\"%1\"").arg(native));
    explorer.startDetached();
#else
    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
#endif
}

QString facts(const DupFile &f)
{
    const QString dims = f.width > 0 ? QStringLiteral("%1 × %2").arg(f.width).arg(f.height) : QObject::tr("size unknown");
    return QStringLiteral("%1  ·  %2  ·  %3").arg(dims, DuplicatesModel::bytesText(f.size),
                                                   f.format.isEmpty() ? QObject::tr("unknown format") : f.format);
}
}  // namespace

void DuplicateFinder::showResult(const DupResult &r)
{
    result_ = r;
    const DupStats &s = r.stats;
    cards_[0]->setValue(s.total);
    cards_[1]->setValue(s.exactGroups, s.exactGroups ? MetricCard::Tone::Bad : MetricCard::Tone::Good);
    cards_[2]->setValue(s.exactFiles);
    cards_[3]->setText(DuplicatesModel::bytesText(s.exactSavings), MetricCard::Tone::Neutral, true);
    cards_[4]->setText(DuplicatesModel::bytesText(s.exactBytes), MetricCard::Tone::Neutral, true);
    cards_[5]->setValue(s.similarGroups);
    cards_[6]->setValue(s.similarFiles);
    cards_[7]->setText(DuplicatesModel::bytesText(s.similarBytes), MetricCard::Tone::Neutral, true);
    similarTab_->setEnabled(r.similarEnabled);
    exactTab_->setText(tr("Exact duplicates (%1)").arg(r.exact.size()));
    similarTab_->setText(tr("Visually similar (%1)").arg(r.similar.size()));
    QString extra;
    if (s.skipped > 0)
        extra = tr("%1 file(s) could not be read or decoded and were skipped. ").arg(s.skipped);
    if (!r.cacheWarning.isEmpty())
        extra += r.cacheWarning;
    if (!extra.isEmpty())
        status_->setText(status_->text() + QLatin1Char(' ') + extra);
    resultsBox_->show();
    placeholder_->hide();
    showKind(!r.exact.isEmpty() || r.similar.isEmpty());
}

void DuplicateFinder::showKind(bool exact)
{
    showExact_ = exact;
    Theme::setProperty(exactTab_, "variant", exact ? QStringLiteral("primary") : QString());
    Theme::setProperty(similarTab_, "variant", exact ? QString() : QStringLiteral("primary"));
    kindNote_->setText(exact ? tr("EXACT: byte-for-byte identical content (SHA-256), whatever the names or folders. "
                                  "Keep one copy; the others are redundant.")
                             : tr("SIMILAR: each image is checked pixel by pixel against the group's first one. "
                                  "Pixel-identical is certain. Visually the same allows resizing and recompression, and "
                                  "very small changes can slip through. Cropped or edited copies are matched by local detail: open Differences before deciding anything."));
    fillGroups();
}

namespace {
int countNamed(const QLayout *l, const QString &objectName)
{
    int n = 0;
    for (int i = 0; i < l->count(); ++i)
        if (QWidget *w = l->itemAt(i)->widget(); w && w->objectName() == objectName)
            ++n;
    return n;
}
}  // namespace

int DuplicateFinder::groupCount() const { return countNamed(membersLayout_, QStringLiteral("dupGroupHeader")); }
int DuplicateFinder::memberRowCount() const { return countNamed(membersLayout_, QStringLiteral("dupRow")); }

// Rebuilds the whole column from the parsed result: [header, numbered indented rows] per group.
void DuplicateFinder::fillGroups()
{
    while (QLayoutItem *item = membersLayout_->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    const QList<DupGroup> &list = showExact_ ? result_.exact : result_.similar;
    if (list.isEmpty()) {
        auto *empty = new QLabel(showExact_ ? tr("No exact duplicates found.") : tr("No visually similar images found."));
        empty->setProperty("role", QStringLiteral("muted"));
        membersLayout_->addWidget(empty);
    }
    for (int gi = 0; gi < list.size() && gi < kMaxGroups; ++gi) {
        const DupGroup &g = list.at(gi);
        if (gi > 0)
            membersLayout_->addSpacing(14);
        membersLayout_->addWidget(groupHeader(g, gi + 1));
        for (int i = 0; i < g.files.size() && i < kMaxRows; ++i)
            membersLayout_->addWidget(memberRow(g, i));
        if (g.files.size() > kMaxRows) {
            auto *more = new QLabel(tr("… and %1 more files in this group.").arg(g.files.size() - kMaxRows));
            more->setContentsMargins(kIndent, 0, 0, 0);
            membersLayout_->addWidget(more);
        }
    }
    if (list.size() > kMaxGroups)
        membersLayout_->addWidget(new QLabel(tr("… and %1 more groups not shown.").arg(list.size() - kMaxGroups)));
    membersLayout_->addStretch(1);
}

QWidget *DuplicateFinder::groupHeader(const DupGroup &g, int number)
{
    const QColor accent = g.exact ? Theme::alert() : Theme::ember();
    auto *head = new QFrame;
    head->setObjectName(QStringLiteral("dupGroupHeader"));
    head->setStyleSheet(QStringLiteral("#dupGroupHeader{background:%1; border:1px solid %2; border-left:4px solid %3;}")
                            .arg(QColor(accent.red(), accent.green(), accent.blue(), 34).name(QColor::HexArgb), accent.name(), accent.name()));
    auto *h = new QHBoxLayout(head);
    h->setContentsMargins(14, 10, 14, 10);
    h->setSpacing(12);
    auto *title = new QLabel(tr("GROUP %1 — %2").arg(number).arg(DuplicatesModel::groupTitle(g).toUpper()));
    title->setStyleSheet(QStringLiteral("color:%1; font-weight:700; letter-spacing:1px; background:transparent; border:none;")
                             .arg(accent.name()));
    h->addWidget(title);
    h->addStretch(1);
    const QString detail = g.exact ? tr("Exact · saves %1").arg(DuplicatesModel::bytesText(g.savingsBytes))
                                   : g.lowest < 0 ? g.category
                                   : g.lowest >= 99.95 ? tr("%1 · %2 match").arg(g.category, DuplicatesModel::similarityText(g.lowest))
                                   : tr("%1 · ≥ %2 match").arg(g.category, DuplicatesModel::similarityText(g.lowest));
    auto *d = new QLabel(detail);
    d->setProperty("role", QStringLiteral("muted"));
    d->setStyleSheet(QStringLiteral("background:transparent; border:none;"));
    h->addWidget(d);
    return head;
}

QWidget *DuplicateFinder::memberRow(const DupGroup &g, int index)
{
    const DupFile &f = g.files.at(index);
    // Outer wrapper provides the indent; the row itself only has a thin separator underneath.
    auto *row = new QFrame;
    row->setObjectName(QStringLiteral("dupRow"));
    row->setStyleSheet(QStringLiteral("#dupRow{border:none; border-bottom:1px solid %1;}").arg(Theme::line().name()));
    auto *h = new QHBoxLayout(row);
    h->setContentsMargins(kIndent, 8, 4, 10);
    h->setSpacing(12);
    auto *num = new QLabel(QString::number(index + 1));
    num->setFixedWidth(22);
    num->setAlignment(Qt::AlignRight | Qt::AlignTop);
    num->setFont(Theme::display(12, QFont::DemiBold));
    num->setProperty("role", QStringLiteral("muted"));
    h->addWidget(num);
    auto *thumb = new QLabel(tr("…"));
    thumb->setFixedSize(kThumb, kThumb);
    thumb->setAlignment(Qt::AlignCenter);
    h->addWidget(thumb);
    // Thumbnails are decoded off the GUI thread, one small scaled read each; the file is only read.
    QPointer<QLabel> target(thumb);
    const QString path = f.path;
    QThreadPool::globalInstance()->start([target, path] {
        const PreviewResult p = PreviewLoader::load(path, kThumb * 2);
        const QImage img = p.ok() ? p.image.scaled(kThumb, kThumb, Qt::KeepAspectRatio, Qt::SmoothTransformation) : QImage();
        // QPointer may only be tested on the GUI thread: the row can be deleted while this runs.
        QMetaObject::invokeMethod(qApp, [target, img] {
            if (!target)
                return;
            if (img.isNull())
                target->setText(QObject::tr("No preview"));
            else
                target->setPixmap(QPixmap::fromImage(img));
        }, Qt::QueuedConnection);
    });

    auto *col = new QVBoxLayout;
    auto *name = new ElidedLabel;
    name->setFullText(f.name);
    name->setFont(Theme::display(11, QFont::DemiBold));
    auto *full = new ElidedLabel;
    full->setFullText(QDir::toNativeSeparators(f.path));
    full->setProperty("role", QStringLiteral("muted"));
    auto *info = new QLabel(facts(f));
    info->setWordWrap(true);
    col->addWidget(name);
    col->addWidget(full);
    col->addWidget(info);
    // Exact groups state their classification once, in the group header. Similar images only add their own score.
    if (!g.exact) {
        auto *badge = new QLabel(f.anchor ? tr("Comparison base (not a preferred copy)")
                                          : f.similarity < 0 ? DuplicatesModel::verdictText(f.verdict, f.transform)
                                          : tr("%1  ·  %2 match").arg(DuplicatesModel::verdictText(f.verdict, f.transform),
                                                                      DuplicatesModel::similarityText(f.similarity)));
        badge->setWordWrap(true);
        badge->setStyleSheet(QStringLiteral("color:%1; font-weight:600;").arg(Theme::ember().name()));
        if (f.identicalCopies > 0)
            info->setText(info->text() + tr("  ·  %1 more identical cop%2 listed under Exact")
                                              .arg(f.identicalCopies).arg(f.identicalCopies == 1 ? tr("y") : tr("ies")));
        col->addWidget(badge);
    }
    h->addLayout(col, 1);

    auto *btns = new QHBoxLayout;
    btns->setSpacing(4);
    auto *open = new ChamferButton(tr("Open"));
    auto *folder = new ChamferButton(tr("Folder"));
    auto *cmp = new ChamferButton(tr("Compare"));
    for (auto *b : {open, folder, cmp}) {
        b->setCompact(true);
        b->setAutoDefault(false);
        btns->addWidget(b);
    }
    open->setToolTip(tr("Open this image in the default viewer"));
    folder->setToolTip(tr("Show this file in its folder"));
    cmp->setToolTip(tr("Compare with %1").arg(g.files.size() > 1 ? g.files.at(index == 0 ? 1 : 0).name : QString()));
    cmp->setEnabled(g.files.size() > 1);
    connect(open, &QPushButton::clicked, this, [path] { QDesktopServices::openUrl(QUrl::fromLocalFile(path)); });
    connect(folder, &QPushButton::clicked, this, [path] { revealInFolder(path); });
    const QString other = g.files.size() > 1 ? g.files.at(index == 0 ? 1 : 0).path : QString();
    connect(cmp, &QPushButton::clicked, this, [this, path, other] { emit compareRequested(path, other); });
    if (!g.exact && g.files.size() > 1) {
        // Always against the group's first image: that is what the row's verdict refers to.
        const QString base = g.files.first().path;
        const QString shown = index == 0 ? g.files.at(1).path : path;
        auto *diff = new ChamferButton(tr("Differences"));
        diff->setCompact(true);
        diff->setAutoDefault(false);
        diff->setToolTip(tr("Highlight where this image differs from the group's first image"));
        connect(diff, &QPushButton::clicked, this, [this, base, shown] { DifferenceView::open(base, shown, this); });
        btns->addWidget(diff);
    }
    btns->addStretch(1);
    col->addSpacing(4);
    col->addLayout(btns);
    return row;
}
