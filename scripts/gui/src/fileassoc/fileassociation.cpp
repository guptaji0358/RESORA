#include "fileassoc/fileassociation.h"

#include <QDir>

#include "fileassoc/assocregistry.h"

namespace fileassoc {
namespace {

const QString kExtKey = QStringLiteral(".resora");
const QString kProgKey = QStringLiteral("RESORA.resoraFile.1");

}  // namespace

bool isSafeExePath(const QString &exePath)
{
    return !exePath.trimmed().isEmpty() && !exePath.contains(QLatin1Char('"'));
}

bool isRegistered(const AssocRegistry &reg)
{
    return reg.defaultValue(kExtKey) == kProgKey;
}

Result registerAssociation(AssocRegistry &reg, const QString &exePath, int iconResourceId)
{
    if (!isSafeExePath(exePath) || iconResourceId >= 0)
        return {Status::InvalidInput, QStringLiteral("The program path cannot be written to the file association.")};

    // Never take over an extension that another program owns.
    const QString current = reg.defaultValue(kExtKey);
    if (!current.isEmpty() && current != kProgKey)
        return {Status::Refused, QStringLiteral(".resora already belongs to another program (%1). Nothing was changed.").arg(current)};

    // Windows Shell (AssocQueryString / ShellExecuteEx) rejects forward slashes in shell\open\command.
    const QString quotedExe = QStringLiteral("\"%1\"").arg(QDir::toNativeSeparators(exePath));
    if (!reg.setDefaultValue(kExtKey, kProgKey)) return {Status::RegistryError, QStringLiteral("Could not write the .resora extension key.")};
    if (!reg.setNamedValue(kExtKey + QStringLiteral("\\OpenWithProgids"), kProgKey, QString()))
        return {Status::RegistryError, QStringLiteral("Could not write OpenWithProgids.")};
    if (!reg.setDefaultValue(kProgKey, QString::fromLatin1(kDescription)))
        return {Status::RegistryError, QStringLiteral("Could not write the RESORA file type.")};
    if (!reg.setDefaultValue(kProgKey + QStringLiteral("\\DefaultIcon"),
                             QStringLiteral("%1,%2").arg(quotedExe).arg(iconResourceId)))
        return {Status::RegistryError, QStringLiteral("Could not write the file icon.")};
    if (!reg.setDefaultValue(kProgKey + QStringLiteral("\\shell\\open\\command"),
                             QStringLiteral("%1 \"%2\"").arg(quotedExe, QStringLiteral("%1"))))
        return {Status::RegistryError, QStringLiteral("Could not write the open command.")};

    reg.notifyAssociationsChanged();
    return {Status::Registered, QString()};
}

Result unregisterAssociation(AssocRegistry &reg)
{
    // Extension key: only our own values are removed, so other programs' subkeys under .resora (for
    // example OpenWithProgids entries) survive. A key is deleted only once it is empty.
    if (reg.defaultValue(kExtKey) == kProgKey) {
        const QString openWith = kExtKey + QStringLiteral("\\OpenWithProgids");
        if (!reg.deleteValue(openWith, kProgKey) || (reg.isKeyEmpty(openWith) && !reg.deleteTree(openWith)))
            return {Status::RegistryError, QStringLiteral("Could not remove the .resora OpenWithProgids entry.")};
        if (!reg.deleteValue(kExtKey, QString()))
            return {Status::RegistryError, QStringLiteral("Could not remove the .resora extension value.")};
        if (reg.isKeyEmpty(kExtKey) && !reg.deleteTree(kExtKey))
            return {Status::RegistryError, QStringLiteral("Could not remove the .resora extension key.")};
    }
    if (reg.keyExists(kProgKey)) {
        if (!reg.deleteTree(kProgKey)) return {Status::RegistryError, QStringLiteral("Could not remove the RESORA file type.")};
    }
    reg.notifyAssociationsChanged();
    return {Status::Unregistered, QString()};
}

}  // namespace fileassoc
