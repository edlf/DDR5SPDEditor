#include <QComboBox>
#include <QLineEdit>

#include "./ui_mainwindow.h"
#include "ddr5spd_structs.h"
#include "mainwindow.h"
#include "profiletab.h"

using namespace profiletab;

namespace {

// Combo box index matches the CommandRate enum order (Undefined, 1n, 2n, 3n).
int commandRateToIndex(CommandRate rate) {
  switch (rate) {
    case CommandRate::_1n:
      return 1;
    case CommandRate::_2n:
      return 2;
    case CommandRate::_3n:
      return 3;
    case CommandRate::Undefined:
    default:
      return 0;
  }
}

CommandRate indexToCommandRate(int index) {
  switch (index) {
    case 1:
      return CommandRate::_1n;
    case 2:
      return CommandRate::_2n;
    case 3:
      return CommandRate::_3n;
    default:
      return CommandRate::Undefined;
  }
}

}  // namespace

void MainWindow::setupXMPTabs() {
  using B = XMP3_Bundle;
  xmpTabs = {
      {"XMP1", &B::profile1, false, &B::isXMP1Enabled, &B::setXMP1Enabled, &B::getXMP1ProfileName, &B::setXMP1ProfileName,
       ui->tabXMPP1, ui->actionWipeProfile1, ui->actionLoadSampleProfile1, ui->actionExportProfile1, ui->actionImportProfile1},
      {"XMP2", &B::profile2, false, &B::isXMP2Enabled, &B::setXMP2Enabled, &B::getXMP2ProfileName, &B::setXMP2ProfileName,
       ui->tabXMPP2, ui->actionWipeProfile2, ui->actionLoadSampleProfile2, ui->actionExportProfile2, ui->actionImportProfile2},
      {"XMP3", &B::profile3, true, &B::isXMP3Enabled, &B::setXMP3Enabled, &B::getXMP3ProfileName, &B::setXMP3ProfileName,
       ui->tabXMPP3, ui->actionWipeProfile3, ui->actionLoadSampleProfile3, ui->actionExportProfile3, ui->actionImportProfile3},
      {"XMPU1", &B::profileUser1, true, nullptr, nullptr, nullptr, nullptr,
       ui->tabXMPU1, ui->actionWipeProfileU1, ui->actionLoadSampleProfileU1, ui->actionExportUserProfile1, ui->actionImportUserProfile1},
      {"XMPU2", &B::profileUser2, false, nullptr, nullptr, nullptr, nullptr,
       ui->tabXMPU2, ui->actionWipeProfileU2, ui->actionLoadSampleProfileU2, ui->actionExportUserProfile2, ui->actionImportUserProfile2},
  };

  for (size_t i = 0; i < xmpTabs.size(); i++) {
    const XMPTab &tab = xmpTabs[i];
    const QString &suffix = tab.suffix;
    Accessor<XMP3_Profile> profile = [this, i]() -> XMP3_Profile & { return xmpProfile(xmpTabs[i]); };

    // Menu actions
    connect(tab.wipe, &QAction::triggered, this, [this, i] { wipeXMPProfile(xmpTabs[i]); });
    connect(tab.loadSample, &QAction::triggered, this, [this, i] { loadSampleXMPProfile(xmpTabs[i]); });
    connect(tab.exportProfile, &QAction::triggered, this, [this, i] { exportXMPProfile(xmpTabs[i]); });
    connect(tab.importProfile, &QAction::triggered, this, [this, i] { importXMPProfile(xmpTabs[i]); });

    // Header (profiles 1-3 only)
    if (tab.setEnabled != nullptr) {
      auto *enabled = findWidget<QCheckBox>(this, "cbEnabled", suffix);
      connect(enabled, &QCheckBox::toggled, this, [this, i](bool value) { (spd->xmpBundle.*xmpTabs[i].setEnabled)(value); });

      auto *name = findWidget<QLineEdit>(this, "leProfileName", suffix);
      connect(name, &QLineEdit::editingFinished, this, [this, i, name] { (spd->xmpBundle.*xmpTabs[i].setName)(name->text().toStdString()); });
    }

    // Profile
    connectProfile(this, suffix, profile);
    connectCASLatencies(this, suffix, profile);

    connect(findWidget<QCheckBox>(this, "cbDynamicMemBoost", suffix), &QCheckBox::toggled, this,
            [profile](bool value) { profile().setIntelDynamicMemoryBoost(value); });
    connect(findWidget<QCheckBox>(this, "cbRealTimeMemOC", suffix), &QCheckBox::toggled, this,
            [profile](bool value) { profile().setRealTimeMemoryFrequencyOC(value); });
    connect(findWidget<QComboBox>(this, "cbCommandRate", suffix), &QComboBox::currentIndexChanged, this,
            [profile](int index) { profile().setCommandRate(indexToCommandRate(index)); });
  }
}

XMP3_Profile &MainWindow::xmpProfile(const XMPTab &tab) {
  return spd->xmpBundle.*tab.profile;
}

void MainWindow::reloadXMPTabs() {
  for (const XMPTab &tab : xmpTabs) {
    reloadXMPTab(tab);
  }
}

void MainWindow::reloadXMPTab(const XMPTab &tab) {
  if (tab.overlapsEXPO && spd->isEXPOPresent()) {
    return;
  }

  const QString &suffix = tab.suffix;

  // XMP Header
  if (tab.isEnabled != nullptr) {
    findWidget<QLineEdit>(this, "leProfileName", suffix)->setText(QString::fromStdString((spd->xmpBundle.*tab.getName)()));
    findWidget<QCheckBox>(this, "cbEnabled", suffix)->setChecked((spd->xmpBundle.*tab.isEnabled)());
  }

  // XMP Profile
  XMP3_Profile &profile = xmpProfile(tab);
  reloadProfile(this, suffix, profile);
  reloadCASLatencies(this, suffix, profile);

  findWidget<QCheckBox>(this, "cbDynamicMemBoost", suffix)->setChecked(profile.getIntelDynamicMemoryBoost());
  findWidget<QCheckBox>(this, "cbRealTimeMemOC", suffix)->setChecked(profile.getRealTimeMemoryFrequencyOC());
  findWidget<QComboBox>(this, "cbCommandRate", suffix)->setCurrentIndex(commandRateToIndex(profile.getCommandRate()));
}

void MainWindow::wipeXMPProfile(const XMPTab &tab) {
  if (tab.setEnabled != nullptr) {
    (spd->xmpBundle.*tab.setEnabled)(false);
  }
  xmpProfile(tab).wipeProfile();
  reloadXMPTab(tab);
}

void MainWindow::loadSampleXMPProfile(const XMPTab &tab) {
  if (tab.setEnabled != nullptr) {
    (spd->xmpBundle.*tab.setEnabled)(true);
  }
  xmpProfile(tab).resetProfile();
  reloadXMPTab(tab);
}

void MainWindow::importXMPProfile(const XMPTab &tab) {
  if (spd == nullptr || (tab.overlapsEXPO && spd->isEXPOPresent())) {
    return;
  }

  xmpProfile(tab).import(readXMPProfileFile());
  reloadXMPTab(tab);
}

void MainWindow::exportXMPProfile(const XMPTab &tab) {
  if (spd == nullptr || (tab.overlapsEXPO && spd->isEXPOPresent())) {
    return;
  }

  writeXMPProfileFile(xmpProfile(tab).getCopy());
}
