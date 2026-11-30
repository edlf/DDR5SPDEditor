// "Module" tab: module type and manufacturing data, SDRAM configuration and
// feature bits, module attributes, support devices and the CUDIMM/CSODIMM
// clock driver outputs (JESD400-5D bytes 1, 3-7, 12-14, 192-213, 229, 233,
// 240-246, 515-550). The form is moduledetailswidget.ui.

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
#include <vector>

#include "./ui_mainwindow.h"
#include "./ui_moduledetailswidget.h"
#include "mainwindow.h"
#include "profiletab.h"

using namespace ddr5_structs;

using namespace profiletab;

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

// SDRAM configuration combos (bytes 5-7): item i shows values[i].
struct ValueCombo {
  const char*                 widget;
  std::vector<unsigned short> values;
  unsigned short (DDR5SPD::*get)() const;
  void (DDR5SPD::*set)(const unsigned short);
};

const ValueCombo valueCombos[] = {
    {"cbBankGroups",        {bankGroupsBitsMap.begin(), bankGroupsBitsMap.end()},               &DDR5SPD::getBankGroups,        &DDR5SPD::setBankGroups       },
    {"cbBanksPerBankGroup", {banksPerBankGroupBitsMap.begin(), banksPerBankGroupBitsMap.end()}, &DDR5SPD::getBanksPerBankGroup, &DDR5SPD::setBanksPerBankGroup},
    {"cbColumnAddresses",   {columnAddressBitsMap.begin(), columnAddressBitsMap.end()},         &DDR5SPD::getColumnAddresses,   &DDR5SPD::setColumnAddresses  },
    {"cbRowAddresses",      {rowAddressBitsMap.begin(), rowAddressBitsMap.end()},               &DDR5SPD::getRowAddresses,      &DDR5SPD::setRowAddresses     },
    {"cbDeviceWidth",       {deviceWidthMap.begin(), deviceWidthMap.end()},                     &DDR5SPD::getDeviceWidth,       &DDR5SPD::setDeviceWidth      },
};

// Index of value in values, or -1 (no selection) for one the spec reserves.
template <class Container, class T>
int indexOf(const Container& values, const T& value) {
  const auto it = std::find(values.begin(), values.end(), value);
  return it == values.end() ? -1 : static_cast<int>(it - values.begin());
}

// Combo boxes list their values in code order, so index == code. A value the
// spec reserves shows no selection.
template <class E>
int comboIndex(E value, E reserved) {
  return value == reserved ? -1 : static_cast<int>(value);
}

// Manufacturer ID bytes in SPD order (JEP106: continuation count, then code).
QString manufacturerText(unsigned short id) {
  return QString("%1 %2").arg(id & 0xFF, 2, 16, QChar('0')).arg(id >> 8, 2, 16, QChar('0')).toUpper();
}

QString deviceText(const DeviceInfo& device, std::string (*typeName)(unsigned char), bool installed) {
  if (!installed) {
    return QObject::tr("Not installed");
  }
  QString name = QString::fromStdString(typeName(device.type));
  if (name.isEmpty()) {
    name = QObject::tr("Reserved type %1").arg(device.type);
  }
  return QObject::tr("%1 rev %2, ID %3").arg(name, QString::fromStdString(revisionToString(device.revision)), manufacturerText(device.manufacturer));
}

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
    const FormFactor previous = spd->getFormFactor();
    const bool       wasUnbuffered = spd->usesUnbufferedAnnex();
    spd->setFormFactor(formFactorComboItems[index]);
    if (!confirmModuleAnnexChange(wasUnbuffered)) {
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

  // SDRAM (bytes 4-7)
  auto* density = findWidget<QComboBox>(moduleForm, "cbDensity");
  connect(density, &QComboBox::currentIndexChanged, this, [this, density, refreshCombo](int index) {
    if (index < 0 || index >= static_cast<int>(densityMap.size())) {
      return;
    }
    spd->setDensity(densityMap[index]);
    refreshCombo(density, indexOf(densityMap, spd->getDensity()));
  });
  auto* dies = findWidget<QComboBox>(moduleForm, "cbDiesPerPackage");
  connect(dies, &QComboBox::currentIndexChanged, this, [this, dies, refreshCombo](int index) {
    if (index < 0 || index > static_cast<int>(DiesPerPackage::_16H_3DS)) {
      return;
    }
    spd->setDiesPerPackage(static_cast<DiesPerPackage>(index));
    refreshCombo(dies, comboIndex(spd->getDiesPerPackage(), DiesPerPackage::Reserved));
  });
  for (const ValueCombo& combo : valueCombos) {
    auto* box = findWidget<QComboBox>(moduleForm, combo.widget);
    connect(box, &QComboBox::currentIndexChanged, this, [this, box, &combo, refreshCombo](int index) {
      if (index < 0 || index >= static_cast<int>(combo.values.size())) {
        return;
      }
      ((*spd).*combo.set)(combo.values[index]);
      refreshCombo(box, indexOf(combo.values, ((*spd).*combo.get)()));
    });
  }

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
  auto* hybridMedia = findWidget<QComboBox>(moduleForm, "cbHybridMedia");
  connect(hybridMedia, &QComboBox::currentIndexChanged, this, [this, hybridMedia, refreshCombo](int index) {
    if (index < 0) {
      return;
    }
    const HybridMedia previous = spd->getHybridMedia();
    const bool        wasUnbuffered = spd->usesUnbufferedAnnex();
    spd->setHybridMedia(static_cast<HybridMedia>(index));
    if (!confirmModuleAnnexChange(wasUnbuffered)) {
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

  for (const QCKOutputWidgets& qck : qckOutputs) {
    const QCKOutput output = qck.output;
    connect(findWidget<QCheckBox>(moduleForm, QString("cbEnabled_%1").arg(qck.suffix)), &QCheckBox::toggled, this,
            [this, output](bool enabled) { spd->setQCKOutputEnabled(output, enabled); });
    connect(findWidget<QComboBox>(moduleForm, QString("cbDrive_%1").arg(qck.suffix)), &QComboBox::currentIndexChanged, this, [this, output](int index) {
      if (index >= 0) spd->setQCKDriveStrength(output, static_cast<QCKDriveStrength>(index));
    });
  }
  for (const bool channelB : {false, true}) {
    connect(findWidget<QComboBox>(moduleForm, channelB ? "cbSlewRate_B" : "cbSlewRate_A"), &QComboBox::currentIndexChanged, this, [this, channelB](int index) {
      if (index >= 0) spd->setQCKSlewRate(channelB, static_cast<QCKSlewRate>(index));
    });
  }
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
  findWidget<QLabel>(moduleForm, "lSPDRevisionValue")
      ->setText(tr("Base %1, module %2 (JESD400-5D: %3, %4)")
                    .arg(QString::fromStdString(revisionToString(spd->getBaseRevision())), QString::fromStdString(revisionToString(spd->getModuleRevision())),
                         QString::fromStdString(revisionToString(latestBaseRevision)),
                         QString::fromStdString(revisionToString(latestUnbufferedModuleRevision))));

  // SDRAM
  findWidget<QComboBox>(moduleForm, "cbDensity")->setCurrentIndex(indexOf(densityMap, spd->getDensity()));
  findWidget<QComboBox>(moduleForm, "cbDiesPerPackage")->setCurrentIndex(comboIndex(spd->getDiesPerPackage(), DiesPerPackage::Reserved));
  for (const ValueCombo& combo : valueCombos) {
    findWidget<QComboBox>(moduleForm, combo.widget)->setCurrentIndex(indexOf(combo.values, ((*spd).*combo.get)()));
  }

  for (const FlagCheckBox& flag : flagCheckBoxes) {
    findWidget<QCheckBox>(moduleForm, flag.widget)->setChecked(((*spd).*flag.get)());
  }
  findWidget<QComboBox>(moduleForm, "cbWritebackSuppressionMR")->setCurrentIndex(spd->isWritebackSuppressionInMR15() ? 1 : 0);
  findWidget<QComboBox>(moduleForm, "cbDCAType")->setCurrentIndex(comboIndex(spd->getDCAType(), DCAType::Reserved));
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
// an RDIMM), so the clock driver fields only apply to unbuffered annex types.
void MainWindow::updateModuleTypeDependentFields() {
  const DeviceInfo ckd = spd->getClockDriver();
  findWidget<QLabel>(moduleForm, "lClockDriverValue")
      ->setText(spd->usesUnbufferedAnnex() ? deviceText(ckd, clockDriverTypeName, ckd.installed) : tr("Not applicable to this module type"));
  auto* clockDriverGroup = findWidget<QGroupBox>(moduleForm, "groupBoxClockDriver");
  clockDriverGroup->setEnabled(spd->hasClockDriver());
  showQCKSettings(clockDriverGroup);
}

// Without a clock driver, bytes 244-246 aren't QCK settings, so the controls
// are left blank instead of showing another annex's bytes.
void MainWindow::showQCKSettings(QGroupBox* clockDriverGroup) {
  const auto blocked = blockSignalsIn(clockDriverGroup);
  const bool known = spd->hasClockDriver();
  for (const QCKOutputWidgets& qck : qckOutputs) {
    findWidget<QCheckBox>(moduleForm, QString("cbEnabled_%1").arg(qck.suffix))->setChecked(known && spd->isQCKOutputEnabled(qck.output));
    findWidget<QComboBox>(moduleForm, QString("cbDrive_%1").arg(qck.suffix))
        ->setCurrentIndex(known ? static_cast<int>(spd->getQCKDriveStrength(qck.output)) : -1);
  }
  findWidget<QComboBox>(moduleForm, "cbSlewRate_A")->setCurrentIndex(known ? comboIndex(spd->getQCKSlewRate(false), QCKSlewRate::Reserved) : -1);
  findWidget<QComboBox>(moduleForm, "cbSlewRate_B")->setCurrentIndex(known ? comboIndex(spd->getQCKSlewRate(true), QCKSlewRate::Reserved) : -1);
}

// Bytes 240-447 aren't converted when byte 3 changes, so moving between the
// unbuffered annex and another one reinterprets them. Returns false to cancel.
bool MainWindow::confirmModuleAnnexChange(const bool wasUnbuffered) {
  if (spd->usesUnbufferedAnnex() == wasUnbuffered) {
    return true;
  }
  const QMessageBox::StandardButton answer = QMessageBox::question(
      this, tr("Change module type"),
      tr("Bytes 240-447 hold settings specific to the module type (for example RDIMM register and data buffer settings) and are not converted.\n"
         "After this change they will be read with a different layout. Change the module type anyway?"),
      QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
  return answer == QMessageBox::Yes;
}
