#include "widgets/comparison/differenceview.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QProcessEnvironment>
#include <QVBoxLayout>

#include "backend/features/duplicatesmodel.h"
#include "backend/process/backendlocator.h"
#include "backend/process/backendprocess.h"
#include "widgets/comparison/imagepane.h"
#include "widgets/dialogs/framelessdialog.h"

DifferenceView::DifferenceView(QWidget *parent) : QWidget(parent)
{
    names_ = new QLabel;
    names_->setProperty("role", QStringLiteral("muted"));
    names_->setWordWrap(true);
    verdict_ = new QLabel;
    verdict_->setWordWrap(true);
    verdict_->setObjectName(QStringLiteral("differenceVerdict"));
    pane_ = new ImagePane;
    pane_->setMinimumSize(520, 360);
    auto *col = new QVBoxLayout(this);
    col->setContentsMargins(0, 0, 0, 0);
    col->addWidget(names_);
    col->addWidget(verdict_);
    col->addWidget(pane_, 1);
}

DifferenceView::~DifferenceView()
{
    if (job_) {
        job_->disconnect(this);
        job_->cancel();
    }
}

void DifferenceView::run(const QString &first, const QString &second)
{
    if (job_)
        return;
    names_->setText(tr("Second image “%1” compared with “%2”. Red marks the areas that differ; "
                       "blue marks parts the first image does not show.")
                        .arg(QFileInfo(second).fileName(), QFileInfo(first).fileName()));
    auto fail = [this](const QString &message) {
        verdict_->setText(tr("Could not compare the images."));
        pane_->setMessage(message, true);
    };
    const BackendLocation loc = locateBackend(QProcessEnvironment::systemEnvironment(), QCoreApplication::applicationDirPath());
    if (!loc.ok()) {
        fail(loc.error);
        return;
    }
    QFile params(dir_.filePath(QStringLiteral("params.json")));
    const QJsonObject body{{QStringLiteral("files"), QJsonArray{first, second}},
                           {QStringLiteral("output"), dir_.filePath(QStringLiteral("difference.png"))}};
    if (!dir_.isValid() || !params.open(QIODevice::WriteOnly) || params.write(QJsonDocument(body).toJson()) < 0) {
        fail(tr("Could not write the temporary request file."));
        return;
    }
    params.close();
    verdict_->setText(tr("Comparing…"));
    pane_->setMessage(tr("Comparing…"));
    job_ = new BackendProcess(this);
    connect(job_, &BackendProcess::succeeded, this, [this](const QJsonValue &data) { showResult(data.toObject()); });
    connect(job_, &BackendProcess::failed, this,
            [fail](const QString &, const QString &message, int, const QString &) { fail(message); });
    job_->start(loc, {QStringLiteral("--params-file"), params.fileName(), QStringLiteral("difference")});
}

void DifferenceView::showResult(const QJsonObject &data)
{
    QString text = DuplicatesModel::verdictText(data.value(QStringLiteral("verdict")).toString(),
                                                data.value(QStringLiteral("transform")).toString());
    const QJsonValue changed = data.value(QStringLiteral("changed_percent"));
    if (changed.isDouble())
        text += tr("  ·  %1% of the picture marked").arg(changed.toDouble(), 0, 'f', 2);
    // The red share alone reads as "nothing" for a crop whose tinted part is large.
    if (const double outside = data.value(QStringLiteral("outside_percent")).toDouble(); outside >= 0.5)
        text += tr(" red, %1% tinted blue (not shown by the first image)").arg(outside, 0, 'f', 2);
    verdict_->setText(text);
    const QImage image(data.value(QStringLiteral("image")).toString());
    if (!image.isNull())
        pane_->setPreview(image, image.size());
    else if (!data.value(QStringLiteral("same_framing")).toBool(true))
        pane_->setMessage(tr("The two pictures have different shapes and no shared detail was found,\n"
                             "so their differences cannot be highlighted."));
    else
        pane_->setMessage(tr("No difference picture is available."), true);
}

QString DifferenceView::verdictText() const
{
    return verdict_->text();
}

void DifferenceView::open(const QString &first, const QString &second, QWidget *parent)
{
    auto *dialog = new FramelessDialog(tr("Differences"), parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->resize(900, 680);
    auto *view = new DifferenceView;
    dialog->bodyLayout()->addWidget(view, 1);
    view->run(QDir::toNativeSeparators(first), QDir::toNativeSeparators(second));
    dialog->open();
}
