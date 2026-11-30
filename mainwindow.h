#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QFileDialog>
#include <QMainWindow>
#include <QMessageBox>
#include <string>
#include <vector>

#include "ddr5spd.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

const QString appName = "DDR5 SPD Editor";

class MainWindow : public QMainWindow {
  Q_OBJECT

 public:
  MainWindow(QWidget *parent = nullptr);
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
  void reloadMiscTab();

  // Slots JEDEC
  void on_spinMinCycleTime_valueChanged(int);
  void on_spinMaxCycleTime_valueChanged(int);
  void on_spinMinCycleTime_editingFinished();
  void on_spinMaxCycleTime_editingFinished();

  // Misc tab
  void update_cbFormFactor();
  void update_cbDensity();
  void update_cbBankGroup();
  void update_cbBanksPerBankGroup();
  void update_cbColumnAddresses();
  void update_cbRowAddresses();
  void update_cdDeviceWidth();
  void on_cbFormFactor_currentIndexChanged(int);
  void on_cdDensity_currentIndexChanged(int);
  void on_cbBankGroup_currentIndexChanged(int);
  void on_cbBanksPerBankGroup_currentIndexChanged(int);
  void on_cbColumnAddresses_currentIndexChanged(int);
  void on_cbRowAddresses_currentIndexChanged(int);
  void on_cdDeviceWidth_currentIndexChanged(int);
  void on_sbManufacturingYear_valueChanged(int);
  void on_sbManufacturingWeek_valueChanged(int);
  void on_sbManufacturingYear_editingFinished();
  void on_sbManufacturingWeek_editingFinished();
  void on_lePartNumber_editingFinished();
  void setDensity(const unsigned int val);

 private:
  // One XMP profile tab and its menu actions. Each tab page holds its own
  // instance of the form in xmpprofilewidget.ui.
  struct XMPTab {
    XMP3_Profile XMP3_Bundle::*profile;
    // XMP profile 3 and user profile 1 share their bytes with the EXPO block,
    // so they are not editable while EXPO is present.
    bool overlapsEXPO;
    // Profiles 1-3 have a name and an enable bit in the XMP header; user
    // profiles have neither (all null).
    const bool (XMP3_Bundle::*isEnabled)();
    void (XMP3_Bundle::*setEnabled)(const bool);
    const std::string (XMP3_Bundle::*getName)();
    void (XMP3_Bundle::*setName)(const std::string);
    const char *fixedName;  // read-only name shown for user profiles
    QWidget *tab;
    QAction *wipe;
    QAction *loadSample;
    QAction *exportProfile;
    QAction *importProfile;
    QWidget *form = nullptr;  // created in setupXMPTabs()
  };

  // One EXPO profile tab and its menu actions; the form is expoprofilewidget.ui.
  struct EXPOTab {
    EXPO_Profile EXPO_Bundle::*profile;
    const bool (EXPO_Bundle::*isEnabled)();
    void (EXPO_Bundle::*setEnabled)(const bool);
    QWidget *tab;
    QAction *exportProfile;
    QAction *importProfile;
    QWidget *form = nullptr;  // created in setupEXPOTabs()
  };

  void setupJEDECTab();
  void setupXMPTabs();
  void setupEXPOTabs();

  XMP3_Profile &xmpProfile(const XMPTab &);
  EXPO_Profile &expoProfile(const EXPOTab &);

  void reloadXMPTab(const XMPTab &);
  void reloadXMPTabs();
  void wipeXMPProfile(const XMPTab &);
  void loadSampleXMPProfile(const XMPTab &);
  void importXMPProfile(const XMPTab &);
  void exportXMPProfile(const XMPTab &);
  XMP_ProfileStruct readXMPProfileFile();
  void writeXMPProfileFile(const XMP_ProfileStruct &);
  // Not wired to any action yet.
  XMP_ProfileStruct importXMPProfileFromEXPO(const EXPO_ProfileStruct &);

  void reloadEXPOTab(const EXPOTab &);
  void reloadEXPOTabs();
  void importEXPOProfile(const EXPOTab &);
  void exportEXPOProfile(const EXPOTab &);
  void copyXMPToEXPO(const EXPOTab &, XMP3_Profile XMP3_Bundle::*, const bool (XMP3_Bundle::*isAvailable)());
  EXPO_ProfileStruct readEXPOProfileFile();
  void writeEXPOProfileFile(const EXPO_ProfileStruct &);

  void clearUI();
  void disableUI();
  void enableUI();
  void toggleUI(const bool);
  void toggleXMPUI(const bool, const bool);
  void toggleEXPOUI(const bool);
  void reloadSPD();
  void reloadXMP_EXPO();

  std::vector<XMPTab> xmpTabs;
  std::vector<EXPOTab> expoTabs;

  DDR5SPD *spd = nullptr;
  Ui::MainWindow *ui;
};
#endif  // MAINWINDOW_H
