#include "fileassoc/assocregistry.h"

#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#endif

namespace {

const QString kRoot = QStringLiteral("Software\\Classes\\");

#ifdef _WIN32

// Relative paths are joined under HKCU\Software\Classes. The root is fixed: there is no way to pass
// HKLM through this class.
class CurrentUserRegistry final : public AssocRegistry
{
public:
    bool keyExists(const QString &relPath) const override
    {
        HKEY key = nullptr;
        const std::wstring full = full_(relPath);
        if (RegOpenKeyExW(HKEY_CURRENT_USER, full.c_str(), 0, KEY_READ, &key) != ERROR_SUCCESS) return false;
        RegCloseKey(key);
        return true;
    }

    QString defaultValue(const QString &relPath) const override
    {
        const std::wstring full = full_(relPath);
        wchar_t buf[1024] = {};
        DWORD bytes = sizeof(buf);
        if (RegGetValueW(HKEY_CURRENT_USER, full.c_str(), nullptr, RRF_RT_REG_SZ, nullptr, buf, &bytes) != ERROR_SUCCESS)
            return {};
        return QString::fromWCharArray(buf);
    }

    bool setDefaultValue(const QString &relPath, const QString &value) override
    {
        return writeString_(relPath, nullptr, value);
    }

    bool setNamedValue(const QString &relPath, const QString &name, const QString &value) override
    {
        return writeString_(relPath, name.toStdWString().c_str(), value);
    }

    bool deleteValue(const QString &relPath, const QString &name) override
    {
        HKEY key = nullptr;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, full_(relPath).c_str(), 0, KEY_SET_VALUE, &key) != ERROR_SUCCESS)
            return true;  // key missing: nothing to delete
        const std::wstring wname = name.toStdWString();
        const LSTATUS rc = RegDeleteValueW(key, name.isEmpty() ? nullptr : wname.c_str());
        RegCloseKey(key);
        return rc == ERROR_SUCCESS || rc == ERROR_FILE_NOT_FOUND;
    }

    bool isKeyEmpty(const QString &relPath) const override
    {
        HKEY key = nullptr;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, full_(relPath).c_str(), 0, KEY_READ, &key) != ERROR_SUCCESS) return true;
        DWORD subkeys = 0;
        DWORD values = 0;
        const LSTATUS rc = RegQueryInfoKeyW(key, nullptr, nullptr, nullptr, &subkeys, nullptr, nullptr, &values,
                                            nullptr, nullptr, nullptr, nullptr);
        RegCloseKey(key);
        return rc == ERROR_SUCCESS && subkeys == 0 && values == 0;
    }

    bool deleteTree(const QString &relPath) override
    {
        const LSTATUS rc = RegDeleteTreeW(HKEY_CURRENT_USER, full_(relPath).c_str());
        return rc == ERROR_SUCCESS || rc == ERROR_FILE_NOT_FOUND;
    }

    void notifyAssociationsChanged() override
    {
        SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
    }

private:
    static std::wstring full_(const QString &relPath)
    {
        return (kRoot + relPath).toStdWString();
    }

    static bool writeString_(const QString &relPath, const wchar_t *name, const QString &value)
    {
        HKEY key = nullptr;
        const std::wstring full = full_(relPath);
        if (RegCreateKeyExW(HKEY_CURRENT_USER, full.c_str(), 0, nullptr, 0, KEY_WRITE, nullptr, &key, nullptr)
            != ERROR_SUCCESS)
            return false;
        const std::wstring data = value.toStdWString();
        const DWORD bytes = static_cast<DWORD>((data.size() + 1) * sizeof(wchar_t));
        const LSTATUS rc = RegSetValueExW(key, name, 0, REG_SZ, reinterpret_cast<const BYTE *>(data.c_str()), bytes);
        RegCloseKey(key);
        return rc == ERROR_SUCCESS;
    }
};

#endif

// Every operation fails. Used off Windows so nothing is ever written there.
class UnsupportedRegistry final : public AssocRegistry
{
public:
    bool keyExists(const QString &) const override { return false; }
    QString defaultValue(const QString &) const override { return {}; }
    bool setDefaultValue(const QString &, const QString &) override { return false; }
    bool setNamedValue(const QString &, const QString &, const QString &) override { return false; }
    bool deleteValue(const QString &, const QString &) override { return false; }
    bool isKeyEmpty(const QString &) const override { return false; }
    bool deleteTree(const QString &) override { return false; }
    void notifyAssociationsChanged() override {}
};

}  // namespace

QString classesRootPath()
{
    return QStringLiteral("HKEY_CURRENT_USER\\") + kRoot;
}

std::unique_ptr<AssocRegistry> makeCurrentUserRegistry()
{
#ifdef _WIN32
    return std::make_unique<CurrentUserRegistry>();
#else
    return std::make_unique<UnsupportedRegistry>();
#endif
}
