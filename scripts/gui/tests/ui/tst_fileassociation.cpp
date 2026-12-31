// Per-user .resora file association logic. Runs against an in-memory registry: the real HKCU
// registry is never written by tests.
#include <QMap>
#include <QSet>
#include <QtTest>

#include "fileassoc/assocregistry.h"
#include "fileassoc/fileassociation.h"
#include "widgets/panels/fileassociationpanel.h"

namespace {

// In-memory AssocRegistry. Keys are relative paths; values are name -> data ("" = default value).
class FakeAssocRegistry final : public AssocRegistry
{
public:
    QSet<QString> keys;
    QMap<QString, QMap<QString, QString>> values;
    QString failOnSetPath;  // setDefaultValue/setNamedValue on this exact path fails
    int notifyCount = 0;
    int writeCount = 0;

    bool keyExists(const QString &rel) const override { return keys.contains(rel); }

    QString defaultValue(const QString &rel) const override { return values.value(rel).value(QString()); }

    bool setDefaultValue(const QString &rel, const QString &value) override
    {
        if (rel == failOnSetPath) return false;
        addKeyWithParents(rel);
        values[rel][QString()] = value;
        ++writeCount;
        return true;
    }

    bool setNamedValue(const QString &rel, const QString &name, const QString &value) override
    {
        if (rel == failOnSetPath) return false;
        addKeyWithParents(rel);
        values[rel][name] = value;
        ++writeCount;
        return true;
    }

    bool deleteValue(const QString &rel, const QString &name) override
    {
        values[rel].remove(name);
        if (values[rel].isEmpty()) values.remove(rel);
        ++writeCount;
        return true;
    }

    bool isKeyEmpty(const QString &rel) const override
    {
        if (!keys.contains(rel)) return true;
        if (!values.value(rel).isEmpty()) return false;
        const QString prefix = rel + QLatin1Char('\\');
        for (const QString &k : keys)
            if (k.startsWith(prefix)) return false;
        return true;
    }

    bool deleteTree(const QString &rel) override
    {
        const QString prefix = rel + QLatin1Char('\\');
        for (auto it = keys.begin(); it != keys.end();) {
            if (*it == rel || it->startsWith(prefix)) {
                values.remove(*it);
                it = keys.erase(it);
            } else {
                ++it;
            }
        }
        return true;
    }

    void notifyAssociationsChanged() override { ++notifyCount; }

    void addKeyWithParents(const QString &rel)
    {
        QString acc;
        for (const QString &part : rel.split(QLatin1Char('\\'))) {
            acc = acc.isEmpty() ? part : acc + QLatin1Char('\\') + part;
            keys.insert(acc);
        }
    }
};

const QString kExe = QStringLiteral("D:\\Apps\\RESORA\\ImageResolutionAnalyzer.exe");
const QString kProg = QStringLiteral("RESORA.resoraFile.1");

}  // namespace

class TstFileAssociation : public QObject
{
    Q_OBJECT
private slots:
    void registerWritesExpectedKeys()
    {
        FakeAssocRegistry reg;
        const auto r = fileassoc::registerAssociation(reg, kExe, -2);
        QCOMPARE(r.status, fileassoc::Status::Registered);
        QCOMPARE(reg.defaultValue(QStringLiteral(".resora")), kProg);
        QVERIFY(reg.values.value(QStringLiteral(".resora\\OpenWithProgids")).contains(kProg));
        QCOMPARE(reg.defaultValue(kProg), QStringLiteral("RESORA dashboard"));
        QCOMPARE(reg.defaultValue(kProg + QStringLiteral("\\DefaultIcon")), QStringLiteral("\"%1\",-2").arg(kExe));
        QCOMPARE(reg.defaultValue(kProg + QStringLiteral("\\shell\\open\\command")),
                 QStringLiteral("\"") + kExe + QStringLiteral("\" \"%1\""));
        QCOMPARE(reg.notifyCount, 1);
        QVERIFY(fileassoc::isRegistered(reg));
    }

    void registerNormalizesForwardSlashes()
    {
        const QString slashExe = QStringLiteral("D:/Apps/RESORA/ImageResolutionAnalyzer.exe");
        FakeAssocRegistry reg;
        QCOMPARE(fileassoc::registerAssociation(reg, slashExe, -2).status, fileassoc::Status::Registered);
        QCOMPARE(reg.defaultValue(kProg + QStringLiteral("\\DefaultIcon")), QStringLiteral("\"%1\",-2").arg(kExe));
        QCOMPARE(reg.defaultValue(kProg + QStringLiteral("\\shell\\open\\command")),
                 QStringLiteral("\"%1\" \"%2\"").arg(kExe, QStringLiteral("%1")));
    }

    void registerQuotesPathWithSpaces()
    {
        // Install folders with spaces must stay one argument: both the icon path and the open command
        // quote the exe, and the document placeholder is written as a literal, quoted %1.
        const QString spaced = QStringLiteral("C:\\Program Files\\RESORA App\\ImageResolutionAnalyzer.exe");
        FakeAssocRegistry reg;
        QCOMPARE(fileassoc::registerAssociation(reg, spaced, -2).status, fileassoc::Status::Registered);
        QCOMPARE(reg.defaultValue(kProg + QStringLiteral("\\DefaultIcon")),
                 QStringLiteral("\"C:\\Program Files\\RESORA App\\ImageResolutionAnalyzer.exe\",-2"));
        QCOMPARE(reg.defaultValue(kProg + QStringLiteral("\\shell\\open\\command")),
                 QStringLiteral("\"C:\\Program Files\\RESORA App\\ImageResolutionAnalyzer.exe\" \"%1\""));
    }

    void registerIsIdempotent()
    {
        FakeAssocRegistry reg;
        QCOMPARE(fileassoc::registerAssociation(reg, kExe, -2).status, fileassoc::Status::Registered);
        const auto keysBefore = reg.keys;
        QCOMPARE(fileassoc::registerAssociation(reg, kExe, -2).status, fileassoc::Status::Registered);
        QCOMPARE(reg.keys, keysBefore);
    }

    void registerRefusesForeignExtension()
    {
        FakeAssocRegistry reg;
        reg.setDefaultValue(QStringLiteral(".resora"), QStringLiteral("Other.Program"));
        const auto keysBefore = reg.keys;
        const int writesBefore = reg.writeCount;
        const auto r = fileassoc::registerAssociation(reg, kExe, -2);
        QCOMPARE(r.status, fileassoc::Status::Refused);
        QCOMPARE(reg.keys, keysBefore);
        QCOMPARE(reg.writeCount, writesBefore);  // nothing written
        QCOMPARE(reg.notifyCount, 0);
        QVERIFY(!fileassoc::isRegistered(reg));
    }

    void registerRejectsUnsafeInput()
    {
        FakeAssocRegistry reg;
        QCOMPARE(fileassoc::registerAssociation(reg, QString(), -2).status, fileassoc::Status::InvalidInput);
        QCOMPARE(fileassoc::registerAssociation(reg, QStringLiteral("C:\\a\"b\\x.exe"), -2).status,
                 fileassoc::Status::InvalidInput);
        QCOMPARE(fileassoc::registerAssociation(reg, kExe, 2).status, fileassoc::Status::InvalidInput);  // must be negative id
        QCOMPARE(reg.writeCount, 0);
        QVERIFY(!fileassoc::isSafeExePath(QStringLiteral("   ")));
        QVERIFY(fileassoc::isSafeExePath(kExe));
    }

    void registryFailureIsReported()
    {
        FakeAssocRegistry reg;
        reg.failOnSetPath = QStringLiteral(".resora");
        const auto r = fileassoc::registerAssociation(reg, kExe, -2);
        QCOMPARE(r.status, fileassoc::Status::RegistryError);
        QVERIFY(!r.detail.isEmpty());
        QCOMPARE(reg.notifyCount, 0);
    }

    void unregisterRemovesOnlyOwnedKeys()
    {
        FakeAssocRegistry reg;
        QCOMPARE(fileassoc::registerAssociation(reg, kExe, -2).status, fileassoc::Status::Registered);
        reg.setDefaultValue(QStringLiteral("Other.Program\\shell\\open\\command"), QStringLiteral("x"));
        const auto r = fileassoc::unregisterAssociation(reg);
        QCOMPARE(r.status, fileassoc::Status::Unregistered);
        QVERIFY(!reg.keyExists(QStringLiteral(".resora")));
        QVERIFY(!reg.keyExists(kProg));
        QVERIFY(reg.keyExists(QStringLiteral("Other.Program\\shell\\open\\command")));  // unrelated kept
        QVERIFY(!fileassoc::isRegistered(reg));
    }

    void unregisterKeepsForeignExtensionButRemovesOwnProgId()
    {
        FakeAssocRegistry reg;
        reg.setDefaultValue(QStringLiteral(".resora"), QStringLiteral("Other.Program"));
        reg.setDefaultValue(kProg, QStringLiteral("RESORA dashboard"));
        QCOMPARE(fileassoc::unregisterAssociation(reg).status, fileassoc::Status::Unregistered);
        QCOMPARE(reg.defaultValue(QStringLiteral(".resora")), QStringLiteral("Other.Program"));
        QVERIFY(!reg.keyExists(kProg));
    }

    void unregisterKeepsOtherProgramsUnderOwnExtension()
    {
        // Unregister removes only RESORA's own values; another program's OpenWithProgids entry survives,
        // and the .resora key itself stays because it is not empty.
        FakeAssocRegistry reg;
        QCOMPARE(fileassoc::registerAssociation(reg, kExe, -2).status, fileassoc::Status::Registered);
        reg.setNamedValue(QStringLiteral(".resora\\OpenWithProgids"), QStringLiteral("Other.Program"), QString());
        QCOMPARE(fileassoc::unregisterAssociation(reg).status, fileassoc::Status::Unregistered);
        QVERIFY(reg.values.value(QStringLiteral(".resora\\OpenWithProgids")).contains(QStringLiteral("Other.Program")));
        QVERIFY(!reg.values.value(QStringLiteral(".resora\\OpenWithProgids")).contains(kProg));
        QVERIFY(reg.keyExists(QStringLiteral(".resora")));
        QVERIFY(reg.defaultValue(QStringLiteral(".resora")).isEmpty());
        QVERIFY(!reg.keyExists(kProg));
        QVERIFY(!fileassoc::isRegistered(reg));
    }

    void unregisterWhenAbsentIsNoop()
    {
        FakeAssocRegistry reg;
        QCOMPARE(fileassoc::unregisterAssociation(reg).status, fileassoc::Status::Unregistered);
        QVERIFY(reg.keys.isEmpty());
    }

    void registerThenUnregisterLeavesNothing()
    {
        FakeAssocRegistry reg;
        QCOMPARE(fileassoc::registerAssociation(reg, kExe, -2).status, fileassoc::Status::Registered);
        QCOMPARE(fileassoc::unregisterAssociation(reg).status, fileassoc::Status::Unregistered);
        QVERIFY(reg.keys.isEmpty());
        QVERIFY(reg.values.isEmpty());
    }

    void panelRegisterAndRemoveUpdateStatus()
    {
        FakeAssocRegistry reg;
        FileAssociationPanel panel(reg, kExe, -2);
        QVERIFY(panel.statusText().contains(QStringLiteral("does not")));
        panel.applyRegister();
        QVERIFY(fileassoc::isRegistered(reg));
        QVERIFY(panel.statusText().contains(QStringLiteral("opens")));
        panel.applyRemove();
        QVERIFY(!fileassoc::isRegistered(reg));
        QVERIFY(panel.statusText().contains(QStringLiteral("does not")));
        QVERIFY(reg.keys.isEmpty());
    }

    void panelIsOptInAndWritesNothingOnOpen()
    {
        // Opening the Settings panel only reads the registry; nothing is written until the user confirms.
        FakeAssocRegistry reg;
        FileAssociationPanel panel(reg, kExe, -2);
        QCOMPARE(reg.writeCount, 0);
        QCOMPARE(reg.notifyCount, 0);
        QVERIFY(reg.keys.isEmpty());
        QVERIFY(!fileassoc::isRegistered(reg));
    }

    void panelShowsRefusalAndWritesNothing()
    {
        FakeAssocRegistry reg;
        reg.setDefaultValue(QStringLiteral(".resora"), QStringLiteral("Other.Program"));
        const auto keysBefore = reg.keys;
        FileAssociationPanel panel(reg, kExe, -2);
        panel.applyRegister();
        QVERIFY(panel.statusText().contains(QStringLiteral("Could not")));
        QCOMPARE(reg.keys, keysBefore);
        QCOMPARE(reg.defaultValue(QStringLiteral(".resora")), QStringLiteral("Other.Program"));
    }

    void registryRootIsCurrentUserOnly()
    {
        // The real registry's root is fixed to HKCU; HKLM cannot be addressed through the seam.
        QVERIFY(classesRootPath().startsWith(QStringLiteral("HKEY_CURRENT_USER\\")));
        QVERIFY(!classesRootPath().contains(QStringLiteral("LOCAL_MACHINE")));
        QVERIFY(classesRootPath().endsWith(QStringLiteral("Software\\Classes\\")));
    }
};

QTEST_MAIN(TstFileAssociation)
#include "tst_fileassociation.moc"
