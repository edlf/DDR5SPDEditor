#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QFileDialog>
#include <QMainWindow>
#include <QMessageBox>
#include <exception>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "ddr5spd.h"
#include "errorlogtab.h"
#include "hexviewtab.h"
#include "organizationtab.h"
#include "sdrampackageform.h"
#include "speedbins.h"

class QGroupBox;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

const QString appName = "DDR5 SPD Editor";

class MainWindow : public QMainWindow {
  Q_OBJECT

 public:
  MainWindow(QWidget* parent = nullptr);
  ~MainWindow();

 private slots:
  void openFile();
  void saveFile();
  bool saveFileEnabled();
  void closeFile();
  bool closeFileEnabled();
  void exit();

  void createXMPBlock();
  void wipeXMP();
  void enableXMPMagicBits();
  void disableXMPMagicBits();

  void createEXPOBlock();
  void wipeEXPO();

  void reloadUI();
  void reloadJEDECTab();
  void showJEDECFrequency();

  // Slots JEDEC
  void on_spinMinCycleTime_valueChanged(int);
  void on_spinMaxCycleTime_valueChanged(int);
  void on_spinMinCycleTime_editingFinished();
  void on_spinMaxCycleTime_editingFinished();

 private:
  // One XMP profile tab and its menu actions. Each tab page holds its own
  // instance of the form in xmpprofilewidget.ui.
  // Profiles 1-3 have a name and an enable bit in the XMP header; user
  // profiles have neither (all null).
  struct XMPHeaderFields {
    bool (XMP3_Bundle::*isEnabled)() const = nullptr;
    void (XMP3_Bundle::*setEnabled)(const bool) = nullptr;
    std::string (XMP3_Bundle::*getName)() const = nullptr;
    void (XMP3_Bundle::*setName)(const std::string) = nullptr;
  };

  struct XMPTabActions {
    QAction* wipe;
    QAction* loadSample;
    QAction* exportProfile;
    QAction* importProfile;
    QAction* loadSpeedBin = nullptr;  // its submenu, created in setupSpeedBinMenus()
  };

  struct XMPTab {
    XMP3_Profile XMP3_Bundle::*profile;
    // XMP profile 3 and user profile 1 share their bytes with the EXPO block,
    // so they are not editable while EXPO is present.
    bool            overlapsEXPO = false;
    XMPHeaderFields header;
    const char*     fixedName = nullptr;  // read-only name shown for user profiles
    QWidget*        tab;
    XMPTabActions   actions;
    QWidget*        form = nullptr;  // created in setupXMPTabs()
  };

  // One EXPO profile tab and its menu actions; the form is expoprofilewidget.ui.
  struct EXPOTab {
    EXPO_Profile EXPO_Bundle::*profile;
    bool (EXPO_Bundle::*isEnabled)() const;
    void (EXPO_Bundle::*setEnabled)(const bool);
    bool (EXPO_Bundle::*hasOptionalTimings)() const;
    void (EXPO_Bundle::*setOptionalTimings)(const bool);
    QWidget* tab;
    QAction* exportProfile;
    QAction* importProfile;
    QAction* loadSpeedBin = nullptr;  // its submenu, created in setupSpeedBinMenus()
    QWidget* form = nullptr;          // created in setupEXPOTabs()
  };

  void setupJEDECTab();
  using SpeedBinLoader = std::function<void(const ddr5_speedbins::SpeedBin&)>;
  void                setupSpeedBinMenus();
  void                addSpeedBinMenu(QMenu* menu, const SpeedBinLoader& load);
  void                loadSpeedBin(const ddr5_speedbins::SpeedBin&);
  void                loadSpeedBinIntoXMP(const XMPTab&, const ddr5_speedbins::SpeedBin&);
  void                loadSpeedBinIntoEXPO(const EXPOTab&, const ddr5_speedbins::SpeedBin&);
  void                showSpeedBinResult(const ddr5_speedbins::SpeedBin&, const ddr5_speedbins::SpeedBinResult&);
  void                setupCopyEXPOToXMPMenu();
  void                copyEXPOToXMP(const XMPTab& target, EXPO_Profile EXPO_Bundle::*source);
  QString             tabTitle(const QWidget* tab) const;
  void                setupXMPTabs();
  void                setupEXPOTabs();
  void                setupModuleTab();
  void                setupOrganizationTab();
  void                setupErrorLogTab();
  void                setupHexTab();
  void                reloadModuleTab();
  void                updateModuleTypeDependentFields();
  ClockDriverSettings selectedClockDriver();
  void                showQCKSettings(QGroupBox* clockDriverGroup);
  void                showNoQCKSettings();
  void                connectManufacturingFields();
  void                reloadManufacturingFields();
  bool                confirmModuleAnnexChange(const ModuleAnnex previous);

  XMP3_Profile& xmpProfile(const XMPTab&);
  EXPO_Profile& expoProfile(const EXPOTab&);

  void reloadXMPTab(const XMPTab&);
  void reloadXMPTabs();
  void wipeXMPProfile(const XMPTab&);
  void loadSampleXMPProfile(const XMPTab&);
  void importXMPProfile(const XMPTab&);
  void exportXMPProfile(const XMPTab&);
  // Ask for a file; nothing if cancelled or unreadable (after telling the user).
  std::optional<ddr5_structs::XMP_ProfileStruct> readXMPProfileFile();
  void                                           writeXMPProfileFile(const ddr5_structs::XMP_ProfileStruct&);

  void                                            reloadEXPOTab(const EXPOTab&);
  void                                            reloadEXPOTabs();
  void                                            importEXPOProfile(const EXPOTab&);
  void                                            exportEXPOProfile(const EXPOTab&);
  void                                            copyXMPToEXPO(const EXPOTab&, XMP3_Profile XMP3_Bundle::*, bool (XMP3_Bundle::*isAvailable)() const);
  std::optional<ddr5_structs::EXPO_ProfileStruct> readEXPOProfileFile();
  void                                            writeEXPOProfileFile(const ddr5_structs::EXPO_ProfileStruct&);
  std::optional<QByteArray>                       readChosenFile(const QString& caption, const QString& filter);
  void                                            writeChosenFile(const QString& caption, const QString& filter, const QByteArray& bytes);
  void                                            writeFileReportingErrors(const QString& fileName, const QByteArray& bytes);
  // Shows an error and returns false when the SPD has no EXPO block.
  bool checkEXPOPresent();
  void showError(const QString& what, const std::exception& error);

  void clearUI();
  void disableUI();
  void enableUI();
  void toggleUI(const bool);
  void toggleXMPUI(const bool xmpPresent, const bool expoPresent);
  void toggleEXPOUI(const bool);
  void reloadXMP_EXPO();

  std::vector<XMPTab>               xmpTabs;
  std::vector<EXPOTab>              expoTabs;
  QWidget*                          moduleForm = nullptr;         // moduledetailswidget.ui, created in setupModuleTab()
  std::unique_ptr<SDRAMPackageForm> firstSDRAMForm;               // the SDRAM group of moduleForm
  OrganizationTab*                  organizationTab = nullptr;    // created in setupOrganizationTab()
  ErrorLogTab*                      errorLogTab = nullptr;        // created in setupErrorLogTab()
  HexViewTab*                       hexViewTab = nullptr;         // created in setupHexTab()
  QMenu*                            jedecMenu = nullptr;          // "JEDEC" menu with the speed bin presets
  QMenu*                            copyEXPOToXMPMenu = nullptr;  // XMP > Copy EXPO profile to XMP

  std::unique_ptr<DDR5SPD> spd;  // the open file; empty when none is open
  Ui::MainWindow*          ui;
};
#endif  // MAINWINDOW_H
