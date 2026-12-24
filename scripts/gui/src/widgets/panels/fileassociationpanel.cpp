#include "widgets/panels/fileassociationpanel.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "fileassoc/assocregistry.h"
#include "fileassoc/fileassociation.h"
#include "widgets/dialogs/confirmdialog.h"

FileAssociationPanel::FileAssociationPanel(AssocRegistry &registry, QString exePath, int iconResourceId, QWidget *parent)
    : QWidget(parent), registry_(registry), exePath_(std::move(exePath)), iconResourceId_(iconResourceId)
{
    auto *title = new QLabel(tr("Open .resora files with RESORA"));
    title->setProperty("role", QStringLiteral("eyebrow"));
    auto *lede = new QLabel(tr("Adds RESORA to the .resora file type for this Windows account only (no administrator rights, "
                               "nothing for other users). It can be removed here at any time. It is never added automatically."));
    lede->setProperty("role", QStringLiteral("muted"));
    lede->setWordWrap(true);
    status_ = new QLabel;
    status_->setWordWrap(true);

    auto *add = new QPushButton(tr("Associate .resora files"));
    auto *remove = new QPushButton(tr("Remove association"));
    // Enter in Settings must not arm these: each opens a confirmation (same rule as the Settings Done button).
    add->setAutoDefault(false);
    remove->setAutoDefault(false);
    connect(add, &QPushButton::clicked, this, [this] {
        if (ConfirmDialog::ask(this, tr("Associate .resora files?"),
                               tr("RESORA will open .resora files for this Windows account. Other users are not affected, "
                                  "and you can remove the association from this window."),
                               tr("Associate"), false))
            applyRegister();
    });
    connect(remove, &QPushButton::clicked, this, [this] {
        if (ConfirmDialog::ask(this, tr("Remove the association?"),
                               tr("Files ending in .resora will no longer open in RESORA for this Windows account. "
                                  "Your dashboard files are not changed."),
                               tr("Remove")))
            applyRemove();
    });

    auto *buttons = new QHBoxLayout;
    buttons->addWidget(add);
    buttons->addWidget(remove);
    buttons->addStretch(1);

    auto *col = new QVBoxLayout(this);
    col->setContentsMargins(0, 0, 0, 0);
    col->addWidget(title);
    col->addWidget(lede);
    col->addWidget(status_);
    col->addLayout(buttons);
    refresh();
}

QString FileAssociationPanel::statusText() const
{
    return status_ ? status_->text() : QString();
}

void FileAssociationPanel::applyRegister()
{
    const fileassoc::Result r = fileassoc::registerAssociation(registry_, exePath_, iconResourceId_);
    if (r.status != fileassoc::Status::Registered) {
        status_->setText(tr("Could not set the association. %1").arg(r.detail));
        return;
    }
    refresh();
}

void FileAssociationPanel::applyRemove()
{
    const fileassoc::Result r = fileassoc::unregisterAssociation(registry_);
    if (r.status != fileassoc::Status::Unregistered) {
        status_->setText(tr("Could not remove the association. %1").arg(r.detail));
        return;
    }
    refresh();
}

void FileAssociationPanel::refresh()
{
    status_->setText(fileassoc::isRegistered(registry_)
                         ? tr("RESORA opens .resora files for this account.")
                         : tr("RESORA does not open .resora files for this account."));
}
