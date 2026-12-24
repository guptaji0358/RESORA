#pragma once
// RESORA Settings (header "SETTINGS" or Ctrl+,). Sections: Saved Locations, .resora file association (opt-in).
#include <memory>

#include "widgets/dialogs/framelessdialog.h"

class AssocRegistry;
class FileAssociationPanel;
class LocationStore;
class SavedLocationsPanel;

class SettingsDialog : public FramelessDialog
{
    Q_OBJECT
public:
    SettingsDialog(LocationStore *store, QWidget *parent = nullptr);
    ~SettingsDialog() override;  // defined in .cpp: AssocRegistry is complete there

    SavedLocationsPanel *locationsPanel() const { return panel_; }

private:
    SavedLocationsPanel *panel_;
    std::unique_ptr<AssocRegistry> registry_;
    FileAssociationPanel *association_ = nullptr;
};
