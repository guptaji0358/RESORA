#pragma once
// "Where do they differ": runs the backend `difference` command on two images and shows its verdict
// and highlight picture. The engine does all comparing; the only file written is a temporary PNG.
#include <QString>
#include <QTemporaryDir>
#include <QWidget>

class BackendProcess;
class ImagePane;
class QJsonObject;
class QLabel;

class DifferenceView : public QWidget
{
    Q_OBJECT
public:
    explicit DifferenceView(QWidget *parent = nullptr);
    ~DifferenceView() override;

    void run(const QString &first, const QString &second);  // single use
    void showResult(const QJsonObject &data);                // what a successful run does
    QString verdictText() const;

    // Opens the view in its own (self-deleting) window over `parent`.
    static void open(const QString &first, const QString &second, QWidget *parent);

private:
    QTemporaryDir dir_;
    QLabel *names_ = nullptr, *verdict_ = nullptr;
    ImagePane *pane_ = nullptr;
    BackendProcess *job_ = nullptr;
};
