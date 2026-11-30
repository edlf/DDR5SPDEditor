#include "mainwindow.h"

#include "./ui_mainwindow.h"
#include "ddr5spd_structs.h"
#include "profiletab.h"
#include "utilities.h"

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), ui(new Ui::MainWindow) {
  ui->setupUi(this);
  clearUI();
  ui->statusbar->showMessage("Welcome", 0);

  // File menu
  connect(ui->actionOpen, &QAction::triggered, this, &MainWindow::openFile);
  connect(ui->actionSave, &QAction::triggered, this, &MainWindow::saveFile);
  connect(ui->actionSave, &QAction::enabledChanged, this, &MainWindow::saveFileEnabled);
  connect(ui->actionClose, &QAction::triggered, this, &MainWindow::closeFile);
  connect(ui->actionClose, &QAction::enabledChanged, this, &MainWindow::closeFileEnabled);
  connect(ui->actionExit, &QAction::triggered, this, &MainWindow::exit);

  // XMP menu
  connect(ui->actionCreate_XMP_Block, &QAction::triggered, this, &MainWindow::createXMPBlock);
  connect(ui->actionEnableXMPmagic, &QAction::triggered, this, &MainWindow::enableXMPMagicBits);
  connect(ui->actionDisableXMPmagic, &QAction::triggered, this, &MainWindow::disableXMPMagicBits);
  connect(ui->actionWipeXMPregion, &QAction::triggered, this, &MainWindow::wipeXMP);

  // EXPO menu
  connect(ui->actionWipeEXPOregion, &QAction::triggered, this, &MainWindow::wipeEXPO);
  connect(ui->actionCreate_EXPO_block, &QAction::triggered, this, &MainWindow::createEXPOBlock);

  // Per-tab widgets and actions. Connected after clearUI() so that clearing
  // the widgets doesn't call into a not-yet-loaded SPD.
  setupJEDECTab();
  setupXMPTabs();
  setupEXPOTabs();

  disableUI();
}

MainWindow::~MainWindow() {
  delete ui;
}

void MainWindow::exit() {
  qApp->exit();
}

void MainWindow::openFile() {
  QString fileName = QFileDialog::getOpenFileName(this, "Open File", QDir::currentPath(), "SPD Files (*.spd *.bin);;All Files (*.*)");
  if (!fileName.isEmpty()) {
    // do something with the selected file
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
      QMessageBox::critical(this, appName, tr("Failed to load file."));
    }

    size_t expectedBytes = 0;

    switch (file.size()) {
      // Regular 1K eeprom size
      case ddr5_structs::eepromBaseSize:
        expectedBytes = ddr5_structs::eepromBaseSize;
        break;
      // CUDIMM 2K size?
      case ddr5_structs::eepromExtendedSize:
        expectedBytes = ddr5_structs::eepromExtendedSize;
        break;
      default:
        QMessageBox::critical(this, appName, tr("Invalid SPD file size."));
        break;
    }

    QByteArray contents = file.readAll();

    if (contents.length() != expectedBytes) {
      QMessageBox::critical(this, appName, tr("Failed to fully load file."));
      return;
    }

    // TODO: Find proper way to do this
    QByteArray spdRawBytes = contents.sliced(0x0, ddr5_structs::eepromBaseSize);
    ddr5_structs::SPD_Struct rawSPD = *reinterpret_cast<ddr5_structs::SPD_Struct *>(spdRawBytes.data());

    if (rawSPD.memoryType != 0x12) {
      QMessageBox::critical(this, appName, tr("Invalid memory type in SPD."));
      return;
    }

    switch (rawSPD.moduleType) {
      case 0x02:  // ModuleType::UnbufferedDIMM
        break;

      case 0x03:  // ModuleType::SO_DIMM
        break;

      case 0x05:  // ModuleType::CUDIMM
        QMessageBox::warning(this, appName, tr("CUDIMM detected. High chance this will mangle your SPD!"));
        break;

      default:
        QMessageBox::warning(this, appName,
                             tr("Untested module type, only UDIMM or SODIMM memory has been "
                                "tested.\nHigh chance this will mangle your SPD!"));
        break;
    }

    QByteArray extraData;

    // Only drop the previous file once the new one has passed validation.
    delete spd;
    spd = nullptr;

    switch (expectedBytes) {
      // Regular 1K eeprom size
      case ddr5_structs::eepromBaseSize:
        spd = new DDR5SPD(rawSPD);
        break;
      // 2K EEPROM keep bytes past 0x400
      case ddr5_structs::eepromExtendedSize:
        extraData = contents.sliced(ddr5_structs::eepromBaseSize, ddr5_structs::eepromBaseSize);
        spd = new DDR5SPD(rawSPD, extraData);
        break;
      default:
        QMessageBox::critical(this, appName, tr("Should never happen.."));
        break;
    }

    if (!spd->isCRCValid()) {
      QMessageBox::warning(this, appName, tr("JEDEC section checksum error, will be fixed by saving."));
    }

    enableUI();
    reloadUI();
  }
}

void MainWindow::saveFile() {
  if (spd != nullptr) {
    // Fix Checksums
    spd->fixCRC();
    if (spd->isXMPPresent()) {
      spd->xmpBundle.fixCRCs();
    }
    if (spd->isEXPOPresent()) {
      spd->expoBundle.fixCRC();
    }

    // Actually save
    QString fileName = QFileDialog::getSaveFileName(this, "Save File", QDir::currentPath(), "SPD Files (*.spd *.bin);;All Files (*.*)");
    if (!fileName.isEmpty()) {
      // save contents to the selected file
      QFile file(fileName);

      if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::critical(this, appName, tr("Failed to save file."));
      }

      if (file.isWritable()) {
        QByteArray bytes = spd->getBytes();
        file.write(bytes, bytes.length());
        file.close();
      } else {
        QMessageBox::critical(this, appName, tr("Failed to save file (read only?)."));
      }
    }
  }
}

void MainWindow::closeFile() {
  disableUI();
  clearUI();

  delete spd;
  spd = nullptr;
}

void MainWindow::createXMPBlock() {
  spd->xmpBundle.resetXMPtoSample();
  reloadSPD();
  reloadUI();
}

void MainWindow::wipeXMP() {
  spd->xmpBundle.wipe();

  reloadSPD();
  reloadXMPTabs();

  toggleXMPUI(true, spd->isEXPOPresent());
}

void MainWindow::createEXPOBlock() {
  spd->expoBundle.resetAndCreateSample();
  reloadSPD();
  reloadUI();
}

void MainWindow::wipeEXPO() {
  spd->expoBundle.wipe();
  reloadSPD();
  reloadUI();
}

EXPO_ProfileStruct MainWindow::readEXPOProfileFile() {
  QString fileName = QFileDialog::getOpenFileName(this, "Open File", QDir::currentPath(), "EXPO Files (*.expo *.bin);;All Files (*.*)");

  if (!fileName.isEmpty()) {
    // do something with the selected file
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
      QMessageBox::critical(this, appName, tr("Failed to load file."));
    }

    if (file.size() != EXPOProfileSize) {
      QMessageBox::critical(this, appName, tr("Invalid EXPO profile file size."));
    }

    QByteArray contents = file.readAll();

    if (contents.length() != EXPOProfileSize) {
      QMessageBox::critical(this, appName, tr("Invalid EXPO profile file size."));
    } else {
      EXPO_ProfileStruct readProfile = *reinterpret_cast<EXPO_ProfileStruct *>(contents.data());
      return readProfile;
    }
  }

  EXPO_ProfileStruct empty{};
  return empty;
}

void MainWindow::writeEXPOProfileFile(const EXPO_ProfileStruct &expoProfile) {
  // Actually save
  QString fileName = QFileDialog::getSaveFileName(this, "Save EXPO File", QDir::currentPath(), "EXPO Files (*.expo *.bin);;All Files (*.*)");

  if (!fileName.isEmpty()) {
    // save contents to the selected file
    QFile file(fileName);

    if (!file.open(QIODevice::WriteOnly)) {
      QMessageBox::critical(this, appName, tr("Failed to save file."));
    }

    if (file.isWritable()) {
      file.write(reinterpret_cast<const char *>(&expoProfile), EXPOProfileSize);
      file.close();
    } else {
      QMessageBox::critical(this, appName, tr("Failed to save file (read only?)."));
    }
  }
}

void MainWindow::writeXMPProfileFile(const XMP_ProfileStruct &xmpProfile) {
  // Actually save
  QString fileName = QFileDialog::getSaveFileName(this, "Save XMP File", QDir::currentPath(), "XMP Files (*.xmp *.bin);;All Files (*.*)");

  if (!fileName.isEmpty()) {
    // save contents to the selected file
    QFile file(fileName);

    if (!file.open(QIODevice::WriteOnly)) {
      QMessageBox::critical(this, appName, tr("Failed to save file."));
    }

    if (file.isWritable()) {
      file.write(reinterpret_cast<const char *>(&xmpProfile), XMPProfileSize);
      file.close();
    } else {
      QMessageBox::critical(this, appName, tr("Failed to save file (read only?)."));
    }
  }
}

XMP_ProfileStruct MainWindow::readXMPProfileFile() {
  QString fileName = QFileDialog::getOpenFileName(this, "Open File", QDir::currentPath(), "XMP Profile Files (*.xmp *.bin);;All Files (*.*)");

  if (!fileName.isEmpty()) {
    // do something with the selected file
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
      QMessageBox::critical(this, appName, tr("Failed to load file."));
    }

    if (file.size() != XMPProfileSize) {
      QMessageBox::critical(this, appName, tr("Invalid XMP 3.0 profile file size."));
    }

    QByteArray contents = file.readAll();

    if (contents.length() != XMPProfileSize) {
      QMessageBox::critical(this, appName, tr("Invalid XMP 3.0 profile file size."));
    } else {
      XMP_ProfileStruct readProfile = *reinterpret_cast<XMP_ProfileStruct *>(contents.data());
      return readProfile;
    }
  }

  XMP_ProfileStruct empty{};
  return empty;
}

void MainWindow::enableXMPMagicBits() {
  spd->xmpBundle.enableMagic();
  reloadSPD();
  reloadUI();
}

void MainWindow::disableXMPMagicBits() {
  spd->xmpBundle.clearMagic();
  reloadSPD();
  reloadUI();
}

bool MainWindow::saveFileEnabled() {
  return spd != nullptr;
}

bool MainWindow::closeFileEnabled() {
  return spd != nullptr;
}

void MainWindow::toggleUI(const bool status) {
  bool disabled = !status;

  ui->tabJEDEC->setDisabled(disabled);
  ui->tabMisc->setDisabled(disabled);

  ui->actionSave->setDisabled(disabled);
  ui->actionClose->setDisabled(disabled);
  ui->actionEnableXMPmagic->setDisabled(disabled);
  ui->actionDisableXMPmagic->setDisabled(disabled);
  ui->actionWipeXMPregion->setDisabled(disabled);
  ui->actionWipeEXPOregion->setDisabled(disabled);
  ui->actionCreate_XMP_Block->setDisabled(disabled);
}

void MainWindow::toggleXMPUI(const bool status, const bool expoPresent) {
  bool disabled = !status;

  for (const XMPTab &tab : xmpTabs) {
    // Leave tabs that overlap the EXPO block alone while EXPO is present.
    if (expoPresent && tab.overlapsEXPO) {
      continue;
    }

    tab.tab->setDisabled(disabled);
    for (QAction *action : {tab.wipe, tab.loadSample, tab.exportProfile, tab.importProfile}) {
      action->setDisabled(disabled);
    }
  }
}

void MainWindow::toggleEXPOUI(const bool status) {
  bool disabled = !status;

  ui->actionWipeEXPOregion->setDisabled(disabled);

  for (const EXPOTab &tab : expoTabs) {
    tab.tab->setDisabled(disabled);
    tab.exportProfile->setDisabled(disabled);
    tab.importProfile->setDisabled(disabled);
  }

  ui->actionCopyXMP1ToExpo1->setDisabled(disabled);
  ui->actionCopyXMP2ToExpo1->setDisabled(disabled);
  ui->actionCopyXMPU2ToExpo1->setDisabled(disabled);
  ui->actionCopyXMP1ToExpo2->setDisabled(disabled);
  ui->actionCopyXMP2ToExpo2->setDisabled(disabled);
  ui->actionCopyXMPU2ToExpo2->setDisabled(disabled);
}

void MainWindow::disableUI() {
  ui->tabWidget->setCurrentWidget(ui->tabJEDEC);
  toggleUI(false);
  toggleXMPUI(false, false);
  toggleEXPOUI(false);
}

void MainWindow::enableUI() {
  if (spd == nullptr) {
    return;
  }

  // Menus
  toggleUI(true);

  reloadXMP_EXPO();

  // Go to JEDEC tab
  ui->tabJEDEC->activateWindow();
}

void MainWindow::reloadSPD() {
  if (spd == nullptr) {
    return;
  }

  // Rebuild the bundles, which decide at construction whether XMP/EXPO exist.
  DDR5SPD *old = spd;
  spd = new DDR5SPD(old->spdStruct, old->extraBytes);
  delete old;
}

void MainWindow::reloadXMP_EXPO() {
  if (spd == nullptr) {
    return;
  }

  if (spd->isXMPPresent()) {
    toggleXMPUI(true, spd->isEXPOPresent());
  }

  if (spd->isEXPOPresent()) {
    toggleEXPOUI(true);
  }
}

void MainWindow::clearUI() {
  QString emptyValue = "-";

  // Frequency
  ui->spinMinCycleTime->clear();
  ui->spinMaxCycleTime->clear();
  ui->labelFrequencyValue->setText(emptyValue);
  ui->labelMTValue->setText(emptyValue);

  // CAS
  for (int cl = profiletab::minCL; cl <= profiletab::maxCL; cl += 2) {
    profiletab::findWidget<QCheckBox>(ui->tabJEDEC, QString("cbCL%1").arg(cl))->setChecked(false);
  }

  ui->spinBoxtAA->setValue(0);
  ui->spinBoxtAA_Ticks->setValue(0);
  ui->spinBoxtRCD->setValue(0);
  ui->spinBoxtRCD_Ticks->setValue(0);
  ui->spinBoxtRP->setValue(0);
  ui->spinBoxtRP_Ticks->setValue(0);
  ui->spinBoxtRAS->setValue(0);
  ui->spinBoxtRAS_Ticks->setValue(0);
  ui->spinBoxtRC->setValue(0);
  ui->spinBoxtRC_Ticks->setValue(0);
  ui->spinBoxtWR->setValue(0);
  ui->spinBoxtWR_Ticks->setValue(0);
  ui->spinBoxtRFC1->setValue(0);
  ui->spinBoxtRFC1_Ticks->setValue(0);
  ui->spinBoxtRFC2->setValue(0);
  ui->spinBoxtRFC2_Ticks->setValue(0);
  ui->spinBoxtRFC->setValue(0);
  ui->spinBoxtRFC_Ticks->setValue(0);
  ui->spinBoxtRRD_L->setValue(0);
  ui->spinBoxtRRD_L_LCLK->setValue(0);
  ui->spinBoxtRRD_L_Ticks->setValue(0);
  ui->spinBoxtCCD_L->setValue(0);
  ui->spinBoxtCCD_L_LCLK->setValue(0);
  ui->spinBoxtCCD_L_Ticks->setValue(0);
  ui->spinBoxtCCD_L_WR->setValue(0);
  ui->spinBoxtCCD_L_WR_LCLK->setValue(0);
  ui->spinBoxtCCD_L_WR_Ticks->setValue(0);
  ui->spinBoxtCCD_L_WR2->setValue(0);
  ui->spinBoxtCCD_L_WR2_LCLK->setValue(0);
  ui->spinBoxtCCD_L_WR2_Ticks->setValue(0);
  ui->spinBoxtFAW->setValue(0);
  ui->spinBoxtFAW_LCLK->setValue(0);
  ui->spinBoxtFAW_Ticks->setValue(0);
  ui->spinBoxtCCD_L_WTR->setValue(0);
  ui->spinBoxtCCD_L_WTR_LCLK->setValue(0);
  ui->spinBoxtCCD_L_WTR_Ticks->setValue(0);
  ui->spinBoxtCCD_S_WTR->setValue(0);
  ui->spinBoxtCCD_S_WTR_LCLK->setValue(0);
  ui->spinBoxtCCD_S_WTR_Ticks->setValue(0);
  ui->spinBoxtRTP->setValue(0);
  ui->spinBoxtRTP_LCLK->setValue(0);
  ui->spinBoxtRTP_Ticks->setValue(0);
}

void MainWindow::reloadUI() {
  if (spd == nullptr) {
    return;
  }

  reloadXMP_EXPO();

  reloadJEDECTab();
  reloadXMPTabs();
  reloadEXPOTabs();
  reloadMiscTab();
}

// EXPO <-> Conversion
XMP_ProfileStruct MainWindow::importXMPProfileFromEXPO(const EXPO_ProfileStruct &expo) {
  XMP_ProfileStruct result;
  result.vdd = expo.vdd;
  result.vddq = expo.vddq;
  result.vpp = expo.vpp;
  result.vmemctrl = utilities::ConvertVoltageToByteDDR5(110);
  result.minCycleTime = expo.minCycleTime;

  // Attempt to guess right CL
  unsigned short CL = utilities::TimeToTicksDDR5(expo.tAA, expo.minCycleTime);

  if (CL % 2 != 0) {
    CL++;
  }

  result.tAA = expo.tAA;
  result.tRCD = expo.tRCD;
  result.tRP = expo.tRP;
  result.tRAS = expo.tRAS;
  result.tRC = expo.tRC;
  result.tWR = expo.tWR;
  result.tRFC1 = expo.tRFC1;
  result.tRFC2 = expo.tRFC2;
  result.tRFC = expo.tRFC;
  result.tRRD_L = expo.tRRD_L;
  result.tCCD_L = expo.tCCD_L;
  result.tCCD_L_WR = expo.tCCD_L_WR;
  result.tCCD_L_WR2 = expo.tCCD_L_WR2;
  result.tFAW = expo.tFAW;
  result.tCCD_L_WTR = expo.tCCD_L_WTR;
  result.tCCD_S_WTR = expo.tCCD_S_WTR;
  result.tRTP = expo.tRTP;

  // Load default values
  result.tRRD_L_lowerLimit = 8;
  result.tCCD_L_WR_lowerLimit = 32;
  result.tCCD_L_WR2_lowerLimit = 16;
  result.tCCD_L_WTR_lowerLimit = 16;
  result.tCCD_S_WTR_lowerLimit = 4;
  result.tCCD_L_lowerLimit = 8;
  result.tRTP_lowerLimit = 12;
  result.tFAW_lowerLimit = 32;
  // setDimmsChannel(1);
  // result.commandRate = CommandRate::_2n;

  return result;
}
