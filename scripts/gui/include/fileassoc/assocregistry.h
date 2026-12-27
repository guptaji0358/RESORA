#pragma once
// Registry seam for the per-user .resora file association. Every key the association touches lives
// under HKCU\Software\Classes; the seam has no way to address HKLM, so machine-wide writes are not
// expressible. Tests use FakeAssocRegistry (in the test file) and never touch the real registry.
#include <memory>

#include <QString>
#include <QStringList>

class AssocRegistry
{
public:
    virtual ~AssocRegistry() = default;

    // Relative path below HKCU\Software\Classes, e.g. ".resora" or "RESORA.resoraFile.1\\shell\\open\\command".
    virtual bool keyExists(const QString &relPath) const = 0;
    // Default (unnamed) value of a key; empty when the key or value is missing.
    virtual QString defaultValue(const QString &relPath) const = 0;
    // Creates the key (and parents) and sets its default value.
    virtual bool setDefaultValue(const QString &relPath, const QString &value) = 0;
    // Creates the key and sets a named string value.
    virtual bool setNamedValue(const QString &relPath, const QString &name, const QString &value) = 0;
    // Deletes one named value (name "" = default value). Missing key or value is success.
    virtual bool deleteValue(const QString &relPath, const QString &name) = 0;
    // True when the key has no values and no subkeys, or does not exist.
    virtual bool isKeyEmpty(const QString &relPath) const = 0;
    // Deletes the key and everything below it. Missing key is success.
    virtual bool deleteTree(const QString &relPath) = 0;
    // Tells the shell that file associations changed so Explorer refreshes icons.
    virtual void notifyAssociationsChanged() = 0;
};

// Real implementation (Windows: RegCreateKeyExW/RegSetValueExW/RegDeleteTreeW under HKCU; elsewhere it
// reports every operation as failed, so nothing is written on other platforms).
std::unique_ptr<AssocRegistry> makeCurrentUserRegistry();

// Prefix every relative path is joined with. Exposed so tests can assert that nothing leaves it.
QString classesRootPath();
