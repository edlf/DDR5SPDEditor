#include "mainwindow.h"

#include <stdexcept>

#include "./ui_mainwindow.h"
#include "ddr5spd_structs.h"
#include "profilebytes.h"
#include "profiletab.h"
#include "timingedit.h"

using namespace ddr5_structs;

namespace {

const QString spdFileFilter = "SPD files (*.spd *.bin);;All files (*.*)";
const QString xmpProfileFileFilter = "XMP profiles (*.xmp *.bin);;All files (*.*)";
const QString expoProfileFileFilter = "EXPO profiles (*.expo *.bin);;All files (*.*)";

// Throws std::runtime_error naming the file and the reason.
QByteArray readFileBytes(const QString& fileName) {
  QFile file(fileName);
  if (!file.open(QIODevice::ReadOnly)) {
    throw std::runtime_error(QString("Can't open %1: %2").arg(fileName, file.errorString()).toStdString());
  }
  return file.readAll();
}

// Throws std::runtime_error naming the file and the reason, including a
// partial write.
void writeFileBytes(const QString& fileName, const QByteArray& bytes) {
  QFile file(fileName);
  if (!file.open(QIODevice::WriteOnly)) {
    throw std::runtime_error(QString("Can't open %1 for writing: %2").arg(fileName, file.errorString()).toStdString());
  }
  if (file.write(bytes) != bytes.size() || !file.flush()) {
    throw std::runtime_error(QString("Couldn't write all of %1: %2").arg(fileName, file.errorString()).toStdString());
  }
}

}  // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent), ui(new Ui::MainWindow) {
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
  setupModuleTab();
  setupOrganizationTab();
  setupErrorLogTab();
  setupHexTab();
  setupSpeedBinMenus();
  setupCopyEXPOToXMPMenu();

  disableUI();
}

MainWindow::~MainWindow() {
  // Qt would delete the widgets after spd is gone, and a focused box reports
  // its edit as finished while being deleted: delete them while spd exists.
  delete centralWidget();
  delete ui;
}

void MainWindow::exit() {
  qApp->exit();
}

void MainWindow::openFile() {
  const std::optional<QByteArray> bytes = readChosenFile(tr("Open SPD"), spdFileFilter);
  if (bytes) {
    SPDLoadError             error;
    std::unique_ptr<DDR5SPD> loaded = DDR5SPD::fromBytes(*bytes, error);
    switch (error) {
      case SPDLoadError::None:
        break;
      case SPDLoadError::InvalidSize:
        QMessageBox::critical(this, appName, tr("Invalid SPD file size."));
        return;
      case SPDLoadError::NotDDR5:
        QMessageBox::critical(this, appName, tr("Invalid memory type in SPD."));
        return;
    }

    // Only plain (non-hybrid) UDIMM and SODIMM modules have been tested.
    const FormFactor formFactor = loaded->getFormFactor();
    const bool       hybrid = loaded->getHybridMedia() != HybridMedia::None;
    if (!hybrid && formFactor == FormFactor::CUDIMM) {
      QMessageBox::warning(this, appName, tr("CUDIMM detected. High chance this will mangle your SPD!"));
    } else if (hybrid || (formFactor != FormFactor::UDIMM && formFactor != FormFactor::SODIMM)) {
      QMessageBox::warning(this, appName,
                           tr("Untested module type, only UDIMM or SODIMM memory has been "
                              "tested.\nHigh chance this will mangle your SPD!"));
    }

    // Only replace the previous file once the new one has passed validation.
    spd = std::move(loaded);
    hexViewTab->setBaseline(spd->getBytes());

    if (!spd->isCRCValid()) {
      QMessageBox::warning(this, appName, tr("JEDEC section checksum error, will be fixed by saving."));
    }

    // BIOS error logs share bytes 640-1023 with XMP and EXPO.
    const size_t errorLogs = spd->findErrorLogs().size();
    if (errorLogs > 0) {
      QMessageBox::warning(this, appName,
                           tr("This SPD contains %n BIOS error log(s) in the end-user area (bytes 640-1023), which XMP and EXPO also use. "
                              "Editing, creating or wiping XMP/EXPO data may overwrite them.",
                              "", static_cast<int>(errorLogs)));
    }

    enableUI();
    reloadUI();
  }
}

void MainWindow::saveFile() {
  if (spd == nullptr) {
    return;
  }
  const QString fileName = QFileDialog::getSaveFileName(this, tr("Save SPD"), QDir::currentPath(), spdFileFilter);
  if (fileName.isEmpty()) {
    return;
  }
  spd->fixAllCRCs();
  const QByteArray bytes = spd->getBytes();
  try {
    writeFileBytes(fileName, bytes);
    hexViewTab->setBaseline(bytes);
  } catch (const std::runtime_error& error) {
    showError(tr("Couldn't save the file."), error);
  }
}

void MainWindow::closeFile() {
  disableUI();
  // Show an empty SPD so no tab keeps the closed file's values.
  spd = std::make_unique<DDR5SPD>(SPD_Struct{});
  reloadUI();
  clearUI();

  spd.reset();
  hexViewTab->setBaseline({});
}

void MainWindow::createXMPBlock() {
  spd->xmpBundle.resetXMPtoSample();
  reloadUI();
}

void MainWindow::wipeXMP() {
  spd->xmpBundle.wipe();
  reloadUI();
}

void MainWindow::createEXPOBlock() {
  spd->createEXPOBlock();
  reloadUI();
}

void MainWindow::wipeEXPO() {
  if (!checkEXPOPresent()) {
    return;
  }
  spd->expoBundle.wipe();
  reloadUI();
}

std::optional<XMP_ProfileStruct> MainWindow::readXMPProfileFile() {
  const std::optional<QByteArray> bytes = readChosenFile(tr("Import XMP profile"), xmpProfileFileFilter);
  if (!bytes) {
    return std::nullopt;
  }
  try {
    return xmpProfileFromBytes(*bytes);
  } catch (const std::invalid_argument& error) {
    showError(tr("This file isn't an XMP 3.0 profile."), error);
    return std::nullopt;
  }
}

void MainWindow::writeXMPProfileFile(const XMP_ProfileStruct& profile) {
  writeChosenFile(tr("Export XMP profile"), xmpProfileFileFilter, toBytes(profile));
}

std::optional<EXPO_ProfileStruct> MainWindow::readEXPOProfileFile() {
  const std::optional<QByteArray> bytes = readChosenFile(tr("Import EXPO profile"), expoProfileFileFilter);
  if (!bytes) {
    return std::nullopt;
  }
  try {
    return expoProfileFromBytes(*bytes);
  } catch (const std::invalid_argument& error) {
    showError(tr("This file isn't an EXPO profile."), error);
    return std::nullopt;
  }
}

void MainWindow::writeEXPOProfileFile(const EXPO_ProfileStruct& profile) {
  writeChosenFile(tr("Export EXPO profile"), expoProfileFileFilter, toBytes(profile));
}

std::optional<QByteArray> MainWindow::readChosenFile(const QString& caption, const QString& filter) {
  const QString fileName = QFileDialog::getOpenFileName(this, caption, QDir::currentPath(), filter);
  if (fileName.isEmpty()) {
    return std::nullopt;
  }
  try {
    return readFileBytes(fileName);
  } catch (const std::runtime_error& error) {
    showError(tr("Couldn't read the file."), error);
    return std::nullopt;
  }
}

void MainWindow::writeChosenFile(const QString& caption, const QString& filter, const QByteArray& bytes) {
  const QString fileName = QFileDialog::getSaveFileName(this, caption, QDir::currentPath(), filter);
  if (!fileName.isEmpty()) {
    writeFileReportingErrors(fileName, bytes);
  }
}

void MainWindow::writeFileReportingErrors(const QString& fileName, const QByteArray& bytes) {
  try {
    writeFileBytes(fileName, bytes);
  } catch (const std::runtime_error& error) {
    showError(tr("Couldn't save the file."), error);
  }
}

bool MainWindow::checkEXPOPresent() {
  if (!spd->isEXPOPresent()) {
    QMessageBox::critical(this, appName, tr("EXPO is not present, please create EXPO block first."));
    return false;
  }
  return true;
}

void MainWindow::showError(const QString& what, const std::exception& error) {
  QMessageBox::critical(this, appName, what + "\n\n" + QString::fromStdString(error.what()));
}

void MainWindow::enableXMPMagicBits() {
  spd->xmpBundle.enableMagic();
  reloadUI();
}

void MainWindow::disableXMPMagicBits() {
  spd->xmpBundle.clearMagic();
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
  ui->tabModule->setDisabled(disabled);
  ui->tabOrganization->setDisabled(disabled);
  ui->tabErrorLogs->setDisabled(disabled);
  ui->tabHex->setDisabled(disabled);
  // Without a file nothing in these menus can work (some actions would
  // dereference a null SPD), so the whole menus are off. With a file open,
  // their actions are enabled one by one as XMP/EXPO blocks exist.
  jedecMenu->setDisabled(disabled);
  ui->menuXMP->setDisabled(disabled);
  ui->menuEXPO->setDisabled(disabled);

  ui->actionSave->setDisabled(disabled);
  ui->actionClose->setDisabled(disabled);
  ui->actionEnableXMPmagic->setDisabled(disabled);
  ui->actionDisableXMPmagic->setDisabled(disabled);
  ui->actionWipeXMPregion->setDisabled(disabled);
  ui->actionCreate_XMP_Block->setDisabled(disabled);
}

void MainWindow::toggleXMPUI(const bool xmpPresent, const bool expoPresent) {
  // Its targets (XMP 1, XMP 2, user profile 2) never overlap the EXPO block.
  copyEXPOToXMPMenu->menuAction()->setEnabled(xmpPresent && expoPresent);
  for (const XMPTab& tab : xmpTabs) {
    // Tabs that overlap the EXPO block are off while EXPO owns those bytes.
    const bool disabled = !xmpPresent || (expoPresent && tab.overlapsEXPO);
    tab.tab->setDisabled(disabled);
    for (QAction* action : {tab.actions.wipe, tab.actions.loadSample, tab.actions.exportProfile, tab.actions.importProfile, tab.actions.loadSpeedBin}) {
      action->setDisabled(disabled);
    }
  }
}

void MainWindow::toggleEXPOUI(const bool status) {
  bool disabled = !status;

  ui->actionWipeEXPOregion->setDisabled(disabled);

  for (const EXPOTab& tab : expoTabs) {
    tab.tab->setDisabled(disabled);
    tab.exportProfile->setDisabled(disabled);
    tab.importProfile->setDisabled(disabled);
    tab.loadSpeedBin->setDisabled(disabled);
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

  toggleUI(true);

  reloadXMP_EXPO();

  ui->tabJEDEC->activateWindow();
}

void MainWindow::reloadXMP_EXPO() {
  if (spd == nullptr) {
    return;
  }

  toggleXMPUI(spd->isXMPPresent(), spd->isEXPOPresent());
  toggleEXPOUI(spd->isEXPOPresent());
}

void MainWindow::clearUI() {
  QString emptyValue = "-";

  ui->spinMinCycleTime->clear();
  ui->spinMaxCycleTime->clear();
  ui->labelFrequencyValue->setText(emptyValue);
  ui->labelMTValue->setText(emptyValue);

  ui->casLatencies->clear();

  for (auto* timing : ui->tabJEDEC->findChildren<TimingEdit*>()) {
    timing->clear();
  }
}

void MainWindow::reloadUI() {
  if (spd == nullptr) {
    return;
  }

  reloadXMP_EXPO();

  reloadJEDECTab();
  reloadXMPTabs();
  reloadEXPOTabs();
  reloadModuleTab();
  organizationTab->reload();
  errorLogTab->reload();
  hexViewTab->reload();
}
