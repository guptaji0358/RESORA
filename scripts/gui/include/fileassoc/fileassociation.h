#pragma once
// Per-user .resora file association (approved design 2026-12-23): HKCU\Software\Classes only, opt-in
// from the UI, reversible. Nothing here runs unless the user asks for it.
#include <QString>

class AssocRegistry;

namespace fileassoc {

inline constexpr const char *kExtension = ".resora";
inline constexpr const char *kProgId = "RESORA.resoraFile.1";
inline constexpr const char *kDescription = "RESORA dashboard";

enum class Status {
    Registered,     // keys written (or rewritten identically)
    Unregistered,   // keys this module owns were removed (or were already absent)
    Refused,        // .resora already belongs to another program; nothing was changed
    InvalidInput,   // exe path or icon spec cannot be written safely
    RegistryError   // a registry call failed; the caller should report it
};

struct Result {
    Status status = Status::RegistryError;
    QString detail;  // user-readable explanation, empty on success
};

// Command line written to shell\open\command: "<exe>" "%1". Rejects paths containing a double quote
// (they would break the quoting) and empty paths.
bool isSafeExePath(const QString &exePath);

// Writes .resora -> RESORA.resoraFile.1 with DefaultIcon "<exe>",<iconResourceId> and the open command.
// iconResourceId is a negative resource id as used by DefaultIcon (e.g. -2 for RC id 2).
// Refuses when .resora already points at a different ProgID.
Result registerAssociation(AssocRegistry &reg, const QString &exePath, int iconResourceId);

// Removes the keys written above. Removes the .resora key only when it still points at our ProgID;
// removes the ProgID tree only. Never touches other programs' associations.
Result unregisterAssociation(AssocRegistry &reg);

// True when .resora currently points at our ProgID.
bool isRegistered(const AssocRegistry &reg);

}  // namespace fileassoc
