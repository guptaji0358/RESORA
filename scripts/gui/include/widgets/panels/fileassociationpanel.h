#pragma once
// Settings section for the per-user .resora association. Nothing is written until the user presses
// the button and confirms in the dialog. The apply/remove slots do the work without a dialog, so
// they can be tested directly.
#include <QWidget>

class AssocRegistry;
class QLabel;

class FileAssociationPanel : public QWidget
{
    Q_OBJECT
public:
    // exePath: the running program; iconResourceId: DefaultIcon id (negative, RC id 2 -> -2).
    FileAssociationPanel(AssocRegistry &registry, QString exePath, int iconResourceId, QWidget *parent = nullptr);

    QString statusText() const;

public slots:
    void applyRegister();  // no confirmation: callers must have asked the user
    void applyRemove();

private:
    void refresh();

    AssocRegistry &registry_;
    QString exePath_;
    int iconResourceId_;
    QLabel *status_ = nullptr;
};
