#pragma once
// Presentation only: gathers input, starts a BackendProcess, shows progress and results.
#include <QElapsedTimer>
#include <QJsonObject>
#include <QMainWindow>
#include <QPointer>

#include "backend/process/backendlocator.h"
#include "backend/workflow/cachecleanupmanager.h"
#include <memory>

#include "backend/dashboard/dashboardstate.h"
#include "backend/process/scanrequest.h"
#include "backend/workflow/importselection.h"
#include "ui/toolrequest.h"

class AppHeader;
class LocationStore;
class BackendProcess;
class SourcePicker;
class QTemporaryFile;
class QCheckBox;
class ProgressPanel;
class QPushButton;
class QLabel;
class QStackedWidget;
class PhaseRail;
class ReportSelector;
class ResultsPanel;
class AnalyticsPanel;
class ComparisonWorkspace;
class DuplicateFinder;
class PropertiesDialog;
class ChamferButton;
class QCheckBox;

class OpenResoraDialog;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    // `locationsFile`: where Saved Locations are stored; empty = the per-user default (tests pass a temp file).
    explicit MainWindow(QWidget *parent = nullptr, const QString &locationsFile = QString());
    ~MainWindow() override;  // releases the active dashboard, then retries pending cache cleanup once

    // Opens the Open-dashboard dialog pre-filled with `path` (a .resora given on the command line or
    // by the Windows file association). The user still confirms; nothing is opened silently.
    void openDashboardPath(const QString &path);

    bool isScanning() const;
    SourcePicker *sourcePicker() const { return source_; }
    LocationStore *locationStore() const { return locations_; }
    ReportSelector *csvSelector() const { return csv_; }
    ReportSelector *txtSelector() const { return txt_; }
    AnalyticsPanel *analyticsPanel() const { return analytics_; }
    // Session whose cache backs the shown dashboard (null for a fresh analysis). Read-only, for tests.
    std::shared_ptr<dashboard::Session> dashboardSession() const { return session_; }
    ComparisonWorkspace *comparison() const { return compare_; }
    bool isComparing() const;
    DuplicateFinder *duplicates() const { return dup_; }
    PropertiesDialog *properties() const { return props_; }
    SourcePicker *analyticsSource() const { return aSource_; }
    Tool currentTool() const;
    void showTool(Tool tool);
    void route(const ToolRequest &request);  // hand-off between independent tools

protected:
#ifdef Q_OS_WIN
    bool nativeEvent(const QByteArray &type, void *message, qintptr *result) override;
#endif
    void closeEvent(QCloseEvent *event) override;

private:
    void buildUi();
    void showPhase(int phase);
    void setNotice(const QString &text);
    void importSources();  // Ctrl+O
    void openSettings();   // Ctrl+,
    void openProperties(); // Ctrl+I
    void openComparison(); // Ctrl+Shift+C
    void openDuplicates(); // Ctrl+Shift+D
    void exportDashboard();    // Ctrl+Shift+E
    void openDashboardFile();  // Ctrl+Shift+O
    void openDashboard(const QString &path);  // shared body; empty path = no pre-filled file
    void openPendingDashboard();
    void discardRunningAnalytics();
    void openInAnalytics();  // Readout hand-off: reuse the scan's analytics
    void retryPendingCleanup();  // one non-blocking pass over failed cache removals (application-level owner)
    void syncCollections();
    ProgressPanel *activeProgress() const;
    void startScan();
    void startAnalytics();  // Refresh in the Analytics view: same import, no reports
    void launch(ScanRequest request);
    void updateAnalyticsControls();
    void cancelScan();
    bool validateInput(ScanRequest *request);
    bool confirmOverwrite(const QString &path);
    void setRunning(bool running);
    void onProgress(qint64 done, qint64 total, const QString &message);
    void onSucceeded(const QJsonValue &data);
    void onFailed(const QString &code, const QString &message, int exitCode, const QString &stderrTail);
    void onCancelled();
    void jobEnded();

    LocationStore *locations_ = nullptr;  // Saved Locations (owned by this window)
    AppHeader *header_ = nullptr;
    PhaseRail *rail_ = nullptr;
    QStackedWidget *stack_ = nullptr;
    QLabel *notice_ = nullptr;
    QLabel *aNotice_ = nullptr;  // the same messages while Analytics is in front
    QPushButton *again_ = nullptr;
    SourcePicker *source_ = nullptr;
    QCheckBox *recursive_ = nullptr;
    ReportSelector *csv_ = nullptr;
    ReportSelector *txt_ = nullptr;
    QCheckBox *txtAnalytics_ = nullptr;
    QPushButton *start_ = nullptr;
    QPushButton *cancel_ = nullptr;
    ProgressPanel *progress_ = nullptr;
    ResultsPanel *results_ = nullptr;
    AnalyticsPanel *analytics_ = nullptr;
    ComparisonWorkspace *compare_ = nullptr;
    DuplicateFinder *dup_ = nullptr;
    PropertiesDialog *props_ = nullptr;
    QStackedWidget *toolStack_ = nullptr;
    QWidget *analyzerPage_ = nullptr, *analyticsPage_ = nullptr;
    SourcePicker *aSource_ = nullptr;
    QCheckBox *aRecursive_ = nullptr;
    ProgressPanel *aProgress_ = nullptr;
    QPushButton *aCancel_ = nullptr;
    // Application-lifetime owner of cache folders whose removal failed. Shared with every Session/dialog.
    std::shared_ptr<dashboard::CacheCleanupManager> cleanup_ = std::make_shared<dashboard::CacheCleanupManager>();
    std::shared_ptr<dashboard::Session> session_;  // opened .resora: keeps its cache alive while displayed
    ImportSelection scannedSelection_;  // source of lastScan_
    bool scannedRecursive_ = true;
    QJsonObject lastScan_;  // data of the last completed scan (for the Analytics hand-off)

    QPointer<BackendProcess> job_;
    QTemporaryFile *paramsFile_ = nullptr;  // selected-image list for the running scan
    ScanRequest request_;
    QElapsedTimer sinceProgress_;
    bool closing_ = false;
    bool dashboardDialogOpen_ = false;  // an export/open dialog is up (re-entrancy guard)
    bool analyticsJob_ = false;  // the running job is an analytics refresh, not a scan
    bool discardAnalytics_ = false;  // newer content replaced the panel: drop the running refresh's result
    QPointer<OpenResoraDialog> openDialog_;  // the Open dialog while it is up
    QString pendingDashboard_;  // .resora received while a dashboard dialog could not take it
};
