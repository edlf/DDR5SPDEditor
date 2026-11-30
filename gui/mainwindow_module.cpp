// "Module" tab: module type and manufacturing data, SDRAM configuration and
// feature bits, module attributes, support devices, the CUDIMM/CSODIMM clock
// driver outputs and the RDIMM/LRDIMM register settings (JESD400-5D bytes 1,
// 3-7, 12-14, 192-213, 229, 233, 240-256, 512-554). The form is
// moduledetailswidget.ui. Also sets up the "Organization" and "Error logs"
// tabs.

#include <QCheckBox>
#include <QComboBox>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>
#include <algorithm>
#include <array>
#include <functional>
#include <utility>
#include <vector>

#include "./ui_mainwindow.h"
#include "./ui_moduledetailswidget.h"
#include "mainwindow.h"
#include "formhelpers.h"
#include "profiletab.h"
#include "registeredannexgroup.h"

using namespace ddr5_structs;

using namespace profiletab;
using formhelpers::comboIndex;
using formhelpers::deviceText;
using formhelpers::indexOf;
using formhelpers::manufacturerText;
using formhelpers::moduleDeviceRoleName;
using formhelpers::parseManufacturer;

namespace {

// A checkbox backed by one SPD bit.
struct FlagCheckBox {
  const char* widget;
  bool (DDR5SPD::*get)() const;
  void (DDR5SPD::*set)(const bool);
};

const FlagCheckBox flagCheckBoxes[] = {
    {"cbSPPRPerBank",          &DDR5SPD::isSPPRPerBank,                   &DDR5SPD::setSPPRPerBank                  },
    {"cbSPPRUndoLock",         &DDR5SPD::isSPPRUndoLockSupported,         &DDR5SPD::setSPPRUndoLockSupported        },
    {"cbBL32",                 &DDR5SPD::isBL32Supported,                 &DDR5SPD::setBL32Supported                },
    {"cbMBISTPPR",             &DDR5SPD::isMBISTPPRSupported,             &DDR5SPD::setMBISTPPRSupported            },
    {"cbPASR",                 &DDR5SPD::isPASRSupported,                 &DDR5SPD::setPASRSupported                },
    {"cbPRAC",                 &DDR5SPD::isPRACSupported,                 &DDR5SPD::setPRACSupported                },
    {"cbWideTemperatureSense", &DDR5SPD::isWideTemperatureSenseSupported, &DDR5SPD::setWideTemperatureSenseSupported},
    {"cbWritebackSuppression", &DDR5SPD::isWritebackSuppressionSupported, &DDR5SPD::setWritebackSuppressionSupported},
    {"cbBoundedFault",         &DDR5SPD::isBoundedFaultSupported,         &DDR5SPD::setBoundedFaultSupported        },
    {"cbHeatSpreader",         &DDR5SPD::hasHeatSpreader,                 &DDR5SPD::setHeatSpreader                 },
    {"cbVinBulkFuse",          &DDR5SPD::isVinBulkFuseInstalled,          &DDR5SPD::setVinBulkFuseInstalled         },
    {"cbVinBulkTVS",           &DDR5SPD::isVinBulkTVSInstalled,           &DDR5SPD::setVinBulkTVSInstalled          },
    {"cbVinMgmtTVS",           &DDR5SPD::isVinMgmtTVSInstalled,           &DDR5SPD::setVinMgmtTVSInstalled          },
};

struct QCKOutputWidgets {
  QCKOutput   output;
  const char* suffix;  // widget name suffix in the form
};

const QCKOutputWidgets qckOutputs[] = {
    {QCKOutput::QCK0_A, "QCK0_A"},
    {QCKOutput::QCK1_A, "QCK1_A"},
    {QCKOutput::QCK0_B, "QCK0_B"},
    {QCKOutput::QCK1_B, "QCK1_B"},
};

// Form factors in the order of the cbFormFactor items.
constexpr std::array<FormFactor, 11> formFactorComboItems{FormFactor::RDIMM,   FormFactor::UDIMM,   FormFactor::SODIMM,     FormFactor::LRDIMM,
                                                          FormFactor::CUDIMM,  FormFactor::CSODIMM, FormFactor::MRDIMM,     FormFactor::CAMM2,
                                                          FormFactor::SOCAMM2, FormFactor::DDIMM,   FormFactor::Solder_down};

}  // namespace

void MainWindow::setupModuleTab() {
  // The form is taller than small screens allow, so it scrolls.
  auto* scroll = new QScrollArea(ui->tabModule);
  scroll->setWidgetResizable(true);
  scroll->setFrameShape(QFrame::NoFrame);
  moduleForm = new QWidget;
  Ui::ModuleDetailsWidget().setupUi(moduleForm);
  scroll->setWidget(moduleForm);
  auto* layout = new QVBoxLayout(ui->tabModule);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->addWidget(scroll);

  // After an edit, show what the SPD actually holds (setters ignore values
  // they can't encode).
  auto refreshCombo = [](QComboBox* box, int index) {
    const QSignalBlocker blocker(box);
    box->setCurrentIndex(index);
  };

  // Module (bytes 3, 515-550)
  auto* formFactor = findWidget<QComboBox>(moduleForm, "cbFormFactor");
  connect(formFactor, &QComboBox::currentIndexChanged, this, [this, formFactor, refreshCombo](int index) {
    if (index < 0 || index >= static_cast<int>(formFactorComboItems.size())) {
      return;
    }
    const FormFactor  previous = spd->getFormFactor();
    const ModuleAnnex previousAnnex = spd->getModuleAnnex();
    spd->setFormFactor(formFactorComboItems[index]);
    if (!confirmModuleAnnexChange(previousAnnex)) {
      spd->setFormFactor(previous);
    }
    refreshCombo(formFactor, indexOf(formFactorComboItems, spd->getFormFactor()));
    updateModuleTypeDependentFields();
  });
  auto* year = findWidget<QSpinBox>(moduleForm, "sbManufacturingYear");
  connect(year, &QSpinBox::valueChanged, this, [this](int value) { spd->setManufacturingYear(value); });
  connect(year, &QSpinBox::editingFinished, this, [this, year] { year->setValue(spd->getManufacturingYear()); });
  auto* week = findWidget<QSpinBox>(moduleForm, "sbManufacturingWeek");
  connect(week, &QSpinBox::valueChanged, this, [this](int value) { spd->setManufacturingWeek(value); });
  connect(week, &QSpinBox::editingFinished, this, [this, week] { week->setValue(spd->getManufacturingWeek()); });
  auto* partNumber = findWidget<QLineEdit>(moduleForm, "lePartNumber");
  connect(partNumber, &QLineEdit::editingFinished, this, [this, partNumber] {
    spd->setPartNumber(partNumber->text().toStdString());
    partNumber->setText(QString::fromStdString(spd->getPartNumber()));
  });

  connectManufacturingFields();

  // SDRAM (bytes 4-7)
  firstSDRAMForm = std::make_unique<SDRAMPackageForm>(moduleForm, "", [this]() -> SDRAMPackage* { return spd ? &spd->firstSDRAM : nullptr; });
  for (const FlagCheckBox& flag : flagCheckBoxes) {
    connect(findWidget<QCheckBox>(moduleForm, flag.widget), &QCheckBox::toggled, this, [this, flag](bool checked) { ((*spd).*flag.set)(checked); });
  }

  // Combo index == the spec's code; -1 is "no selection" and changes nothing.
  connect(findWidget<QComboBox>(moduleForm, "cbWritebackSuppressionMR"), &QComboBox::currentIndexChanged, this, [this](int index) {
    if (index >= 0) spd->setWritebackSuppressionInMR15(index == 1);
  });
  connect(findWidget<QComboBox>(moduleForm, "cbDCAType"), &QComboBox::currentIndexChanged, this, [this](int index) {
    if (index >= 0) spd->setDCAType(static_cast<DCAType>(index));
  });
  connect(findWidget<QComboBox>(moduleForm, "cbHashingSequence"), &QComboBox::currentIndexChanged, this, [this](int index) {
    if (index >= 0) spd->setHashingSequence(static_cast<HashingSequence>(index));
  });
  auto* hybridMedia = findWidget<QComboBox>(moduleForm, "cbHybridMedia");
  connect(hybridMedia, &QComboBox::currentIndexChanged, this, [this, hybridMedia, refreshCombo](int index) {
    if (index < 0) {
      return;
    }
    const HybridMedia previous = spd->getHybridMedia();
    const ModuleAnnex previousAnnex = spd->getModuleAnnex();
    spd->setHybridMedia(static_cast<HybridMedia>(index));
    if (!confirmModuleAnnexChange(previousAnnex)) {
      spd->setHybridMedia(previous);
    }
    refreshCombo(hybridMedia, comboIndex(spd->getHybridMedia(), HybridMedia::Reserved));
    updateModuleTypeDependentFields();
  });
  connect(findWidget<QComboBox>(moduleForm, "cbTemperatureRange"), &QComboBox::currentIndexChanged, this, [this](int index) {
    if (index >= 0 && index < static_cast<int>(operatingTemperatureRangeMap.size())) {
      spd->setOperatingTemperatureRange(operatingTemperatureRangeMap[index]);
    }
  });
  connect(findWidget<QComboBox>(moduleForm, "cbDRAMRows"), &QComboBox::currentIndexChanged, this, [this](int index) {
    if (index >= 0) spd->setDRAMRows(index + 1);  // items are 1, 2, 3, 4 rows
  });

  connect(findWidget<QComboBox>(moduleForm, "cbClockDriver"), &QComboBox::currentIndexChanged, this,
          [this] { showQCKSettings(findWidget<QGroupBox>(moduleForm, "groupBoxClockDriver")); });
  for (const QCKOutputWidgets& qck : qckOutputs) {
    const QCKOutput output = qck.output;
    connect(findWidget<QCheckBox>(moduleForm, QString("cbEnabled_%1").arg(qck.suffix)), &QCheckBox::toggled, this,
            [this, output](bool enabled) { selectedClockDriver().setQCKOutputEnabled(output, enabled); });
    connect(findWidget<QComboBox>(moduleForm, QString("cbDrive_%1").arg(qck.suffix)), &QComboBox::currentIndexChanged, this, [this, output](int index) {
      if (index >= 0) selectedClockDriver().setQCKDriveStrength(output, static_cast<QCKDriveStrength>(index));
    });
  }
  for (const bool channelB : {false, true}) {
    connect(findWidget<QComboBox>(moduleForm, channelB ? "cbSlewRate_B" : "cbSlewRate_A"), &QComboBox::currentIndexChanged, this, [this, channelB](int index) {
      if (index >= 0) selectedClockDriver().setQCKSlewRate(channelB, static_cast<QCKSlewRate>(index));
    });
  }

  findWidget<RegisteredAnnexGroup>(moduleForm, "groupBoxRegisters")->setSPDSource([this] { return spd.get(); });
}

// Bytes 512-514, 517-520 and 551-554. Hex fields take effect when editing
// finishes; text that isn't a full value shows the SPD's value again.
void MainWindow::connectManufacturingFields() {
  auto* moduleManufacturer = findWidget<QLineEdit>(moduleForm, "leModuleManufacturer");
  connect(moduleManufacturer, &QLineEdit::editingFinished, this, [this, moduleManufacturer] {
    unsigned short id = 0;
    if (parseManufacturer(moduleManufacturer->text(), id)) spd->setModuleManufacturer(id);
    reloadManufacturingFields();
  });
  auto* dramManufacturer = findWidget<QLineEdit>(moduleForm, "leDRAMManufacturer");
  connect(dramManufacturer, &QLineEdit::editingFinished, this, [this, dramManufacturer] {
    unsigned short id = 0;
    if (parseManufacturer(dramManufacturer->text(), id)) spd->setDRAMManufacturer(id);
    reloadManufacturingFields();
  });
  auto* serial = findWidget<QLineEdit>(moduleForm, "leSerialNumber");
  connect(serial, &QLineEdit::editingFinished, this, [this, serial] {
    bool               valid = false;
    const unsigned int value = serial->text().toUInt(&valid, 16);
    if (valid && serial->hasAcceptableInput()) spd->setSerialNumber(value);
    reloadManufacturingFields();
  });
  auto* stepping = findWidget<QLineEdit>(moduleForm, "leDRAMStepping");
  connect(stepping, &QLineEdit::editingFinished, this, [this, stepping] {
    bool       valid = false;
    const uint value = stepping->text().toUInt(&valid, 16);
    if (valid && stepping->hasAcceptableInput()) spd->setDRAMStepping(static_cast<unsigned char>(value));
    reloadManufacturingFields();
  });
  connect(findWidget<QSpinBox>(moduleForm, "sbManufacturingLocation"), &QSpinBox::valueChanged, this,
          [this](int value) { spd->setManufacturingLocation(static_cast<unsigned char>(value)); });
  connect(findWidget<QSpinBox>(moduleForm, "sbModuleRevisionCode"), &QSpinBox::valueChanged, this,
          [this](int value) { spd->setModuleRevisionCode(static_cast<unsigned char>(value)); });
}

void MainWindow::reloadManufacturingFields() {
  const auto blocked = blockSignalsIn(findWidget<QGroupBox>(moduleForm, "groupBoxModule"));
  findWidget<QLineEdit>(moduleForm, "leModuleManufacturer")->setText(manufacturerText(spd->getModuleManufacturer()));
  findWidget<QSpinBox>(moduleForm, "sbManufacturingLocation")->setValue(spd->getManufacturingLocation());
  findWidget<QLineEdit>(moduleForm, "leSerialNumber")->setText(QString("%1").arg(spd->getSerialNumber(), 8, 16, QChar('0')).toUpper());
  findWidget<QSpinBox>(moduleForm, "sbModuleRevisionCode")->setValue(spd->getModuleRevisionCode());
  findWidget<QLineEdit>(moduleForm, "leDRAMManufacturer")->setText(manufacturerText(spd->getDRAMManufacturer()));
  findWidget<QLineEdit>(moduleForm, "leDRAMStepping")->setText(QString("%1").arg(spd->getDRAMStepping(), 2, 16, QChar('0')).toUpper());
}

void MainWindow::setupOrganizationTab() {
  auto* scroll = new QScrollArea(ui->tabOrganization);
  scroll->setWidgetResizable(true);
  scroll->setFrameShape(QFrame::NoFrame);
  organizationTab = new OrganizationTab;
  organizationTab->setSPDSource([this] { return spd.get(); });
  scroll->setWidget(organizationTab);
  auto* layout = new QVBoxLayout(ui->tabOrganization);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->addWidget(scroll);

  errorLogTab = new ErrorLogTab;
  errorLogTab->setSPDSource([this] { return spd.get(); });
  auto* errorLogLayout = new QVBoxLayout(ui->tabErrorLogs);
  errorLogLayout->setContentsMargins(0, 0, 0, 0);
  errorLogLayout->addWidget(errorLogTab);
}

void MainWindow::reloadModuleTab() {
  // Showing values is not an edit: nothing here may write to the SPD.
  const auto blocked = blockSignalsIn(moduleForm);

  // Module
  findWidget<QComboBox>(moduleForm, "cbFormFactor")->setCurrentIndex(indexOf(formFactorComboItems, spd->getFormFactor()));
  findWidget<QSpinBox>(moduleForm, "sbManufacturingYear")->setValue(spd->getManufacturingYear());
  findWidget<QSpinBox>(moduleForm, "sbManufacturingWeek")->setValue(spd->getManufacturingWeek());
  findWidget<QLineEdit>(moduleForm, "lePartNumber")->setText(QString::fromStdString(spd->getPartNumber()));
  // Read-only: JESD400-5D is base 1.4, unbuffered module section 1.2.
  const unsigned short deviceSize = spd->getSPDDeviceSize();
  findWidget<QLabel>(moduleForm, "lSPDDeviceValue")
      ->setText(tr("%1, beta level %2").arg(deviceSize == 0 ? tr("Size undefined") : tr("%1 bytes").arg(deviceSize)).arg(spd->getBetaLevel()));
  findWidget<QLabel>(moduleForm, "lSPDRevisionValue")
      ->setText(tr("Base %1, module %2 (JESD400-5D: %3, %4)")
                    .arg(QString::fromStdString(revisionToString(spd->getBaseRevision())), QString::fromStdString(revisionToString(spd->getModuleRevision())),
                         QString::fromStdString(revisionToString(latestBaseRevision)),
                         QString::fromStdString(revisionToString(latestUnbufferedModuleRevision))));

  reloadManufacturingFields();

  firstSDRAMForm->reload();

  for (const FlagCheckBox& flag : flagCheckBoxes) {
    findWidget<QCheckBox>(moduleForm, flag.widget)->setChecked(((*spd).*flag.get)());
  }
  findWidget<QComboBox>(moduleForm, "cbWritebackSuppressionMR")->setCurrentIndex(spd->isWritebackSuppressionInMR15() ? 1 : 0);
  findWidget<QComboBox>(moduleForm, "cbDCAType")->setCurrentIndex(comboIndex(spd->getDCAType(), DCAType::Reserved));
  findWidget<QComboBox>(moduleForm, "cbHashingSequence")->setCurrentIndex(comboIndex(spd->getHashingSequence(), HashingSequence::Reserved));
  findWidget<QComboBox>(moduleForm, "cbHybridMedia")->setCurrentIndex(comboIndex(spd->getHybridMedia(), HybridMedia::Reserved));
  findWidget<QComboBox>(moduleForm, "cbTemperatureRange")
      ->setCurrentIndex(comboIndex(spd->getOperatingTemperatureRange(), OperatingTemperatureRange::Reserved));
  findWidget<QComboBox>(moduleForm, "cbDRAMRows")->setCurrentIndex(static_cast<int>(spd->getDRAMRows()) - 1);  // 0 rows (undefined) -> -1

  // Support devices (read-only): part, revision and JEP106 manufacturer ID bytes.
  const DeviceInfo hub = spd->getSPDHub();
  findWidget<QLabel>(moduleForm, "lSPDHubValue")->setText(deviceText(hub, spdHubTypeName, hub.installed));
  for (unsigned int pmicIndex = 0; pmicIndex < 3; pmicIndex++) {
    const DeviceInfo pmic = spd->getPMIC(pmicIndex);
    findWidget<QLabel>(moduleForm, QString("lPMIC%1Value").arg(pmicIndex))->setText(deviceText(pmic, pmicTypeName, pmic.installed));
  }
  const DeviceInfo ts = spd->getThermalSensors();
  QString          tsText = deviceText(ts, thermalSensorTypeName, ts.installed || ts.secondInstalled);
  if (ts.installed || ts.secondInstalled) {
    tsText += ts.installed && ts.secondInstalled ? tr(" (TS0 and TS1)") : ts.installed ? tr(" (TS0)") : tr(" (TS1)");
  }
  findWidget<QLabel>(moduleForm, "lThermalSensorsValue")->setText(tsText);

  updateModuleTypeDependentFields();
}

// Bytes 240-447 mean different things per module type (e.g. RCD settings on
// an RDIMM), so each group only applies to the module types whose annex it
// describes.
void MainWindow::updateModuleTypeDependentFields() {
  showModuleDevices();
  auto* clockDriverGroup = findWidget<QGroupBox>(moduleForm, "groupBoxClockDriver");
  clockDriverGroup->setEnabled(spd->hasClockDriver());
  showQCKSettings(clockDriverGroup);
  findWidget<RegisteredAnnexGroup>(moduleForm, "groupBoxRegisters")->reload();
}

// Bytes 240-247: up to two devices, depending on the module type.
void MainWindow::showModuleDevices() {
  const std::vector<ModuleDevice> devices = spd->getModuleDevices();
  for (size_t row = 0; row < 2; row++) {
    auto*      label = findWidget<QLabel>(moduleForm, QString("labelModuleDevice%1").arg(row));
    auto*      value = findWidget<QLabel>(moduleForm, QString("lModuleDevice%1Value").arg(row));
    const bool shown = row < devices.size();
    label->setVisible(shown || row == 0);
    value->setVisible(shown || row == 0);
    label->setText(shown ? moduleDeviceRoleName(devices[row].role) : tr("Module devices"));
    value->setText(shown ? deviceText(devices[row]) : tr("None for this module type"));
  }
}

// The clock driver the QCK controls edit: CAMM2 modules have two.
ClockDriverSettings MainWindow::selectedClockDriver() {
  const int index = findWidget<QComboBox>(moduleForm, "cbClockDriver")->currentIndex();
  return spd->clockDriverSettings(index < 0 ? 0 : static_cast<unsigned int>(index));
}

// Without a clock driver, the QCK bytes don't exist, so the controls are left
// blank instead of showing another annex's bytes.
void MainWindow::showQCKSettings(QGroupBox* clockDriverGroup) {
  const auto blocked = blockSignalsIn(clockDriverGroup);
  auto*      driverChoice = findWidget<QComboBox>(moduleForm, "cbClockDriver");
  const int  drivers = static_cast<int>(spd->getClockDriverCount());
  driverChoice->setEnabled(drivers > 1);
  if (driverChoice->currentIndex() < 0 || driverChoice->currentIndex() >= drivers) {
    driverChoice->setCurrentIndex(drivers > 0 ? 0 : -1);
  }
  if (drivers == 0) {
    showNoQCKSettings();
    return;
  }
  const ClockDriverSettings settings = std::as_const(*spd).clockDriverSettings(driverChoice->currentIndex());
  for (const QCKOutputWidgets& qck : qckOutputs) {
    findWidget<QCheckBox>(moduleForm, QString("cbEnabled_%1").arg(qck.suffix))->setChecked(settings.isQCKOutputEnabled(qck.output));
    findWidget<QComboBox>(moduleForm, QString("cbDrive_%1").arg(qck.suffix))->setCurrentIndex(static_cast<int>(settings.getQCKDriveStrength(qck.output)));
  }
  findWidget<QComboBox>(moduleForm, "cbSlewRate_A")->setCurrentIndex(comboIndex(settings.getQCKSlewRate(false), QCKSlewRate::Reserved));
  findWidget<QComboBox>(moduleForm, "cbSlewRate_B")->setCurrentIndex(comboIndex(settings.getQCKSlewRate(true), QCKSlewRate::Reserved));
}

void MainWindow::showNoQCKSettings() {
  for (const QCKOutputWidgets& qck : qckOutputs) {
    findWidget<QCheckBox>(moduleForm, QString("cbEnabled_%1").arg(qck.suffix))->setChecked(false);
    findWidget<QComboBox>(moduleForm, QString("cbDrive_%1").arg(qck.suffix))->setCurrentIndex(-1);
  }
  findWidget<QComboBox>(moduleForm, "cbSlewRate_A")->setCurrentIndex(-1);
  findWidget<QComboBox>(moduleForm, "cbSlewRate_B")->setCurrentIndex(-1);
}

// Bytes 240-447 aren't converted when byte 3 changes, so moving to a module
// type with another annex reinterprets them. Returns false to cancel.
bool MainWindow::confirmModuleAnnexChange(const ModuleAnnex previous) {
  if (spd->getModuleAnnex() == previous) {
    return true;
  }
  const QMessageBox::StandardButton answer = QMessageBox::question(
      this, tr("Change module type"),
      tr("Bytes 240-447 hold settings specific to the module type (for example RDIMM register and data buffer settings) and are not converted.\n"
         "After this change they will be read with a different layout. Change the module type anyway?"),
      QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
  return answer == QMessageBox::Yes;
}
