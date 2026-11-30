#include <QComboBox>
#include <QLineEdit>
#include <stdexcept>

#include "./ui_mainwindow.h"
#include "./ui_xmpprofilewidget.h"
#include "ddr5spd_structs.h"
#include "mainwindow.h"
#include "profiletab.h"

using namespace ddr5_structs;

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
      {.profile = &B::profile1,
       .header = {&B::isXMP1Enabled, &B::setXMP1Enabled, &B::getXMP1ProfileName, &B::setXMP1ProfileName},
       .tab = ui->tabXMPP1,
       .actions = {ui->actionWipeProfile1, ui->actionLoadSampleProfile1, ui->actionExportProfile1, ui->actionImportProfile1}},
      {.profile = &B::profile2,
       .header = {&B::isXMP2Enabled, &B::setXMP2Enabled, &B::getXMP2ProfileName, &B::setXMP2ProfileName},
       .tab = ui->tabXMPP2,
       .actions = {ui->actionWipeProfile2, ui->actionLoadSampleProfile2, ui->actionExportProfile2, ui->actionImportProfile2}},
      {.profile = &B::profile3,
       .overlapsEXPO = true,
       .header = {&B::isXMP3Enabled, &B::setXMP3Enabled, &B::getXMP3ProfileName, &B::setXMP3ProfileName},
       .tab = ui->tabXMPP3,
       .actions = {ui->actionWipeProfile3, ui->actionLoadSampleProfile3, ui->actionExportProfile3, ui->actionImportProfile3}},
      {.profile = &B::profileUser1,
       .overlapsEXPO = true,
       .fixedName = "User Profile 1",
       .tab = ui->tabXMPU1,
       .actions = {ui->actionWipeProfileU1, ui->actionLoadSampleProfileU1, ui->actionExportUserProfile1, ui->actionImportUserProfile1}},
      {.profile = &B::profileUser2,
       .fixedName = "User Profile 2",
       .tab = ui->tabXMPU2,
       .actions = {ui->actionWipeProfileU2, ui->actionLoadSampleProfileU2, ui->actionExportUserProfile2, ui->actionImportUserProfile2}},
  };

  for (size_t tabIndex = 0; tabIndex < xmpTabs.size(); tabIndex++) {
    XMPTab& tab = xmpTabs[tabIndex];
    tab.form = addProfileForm<Ui::XMPProfileWidget>(tab.tab);
    QWidget*               form = tab.form;
    Accessor<XMP3_Profile> profile = [this, tabIndex]() -> XMP3_Profile& { return xmpProfile(xmpTabs[tabIndex]); };

    // Menu actions
    connect(tab.actions.wipe, &QAction::triggered, this, [this, tabIndex] { wipeXMPProfile(xmpTabs[tabIndex]); });
    connect(tab.actions.loadSample, &QAction::triggered, this, [this, tabIndex] { loadSampleXMPProfile(xmpTabs[tabIndex]); });
    connect(tab.actions.exportProfile, &QAction::triggered, this, [this, tabIndex] { exportXMPProfile(xmpTabs[tabIndex]); });
    connect(tab.actions.importProfile, &QAction::triggered, this, [this, tabIndex] { importXMPProfile(xmpTabs[tabIndex]); });

    // Header: profiles 1-3 have an editable name and an enable bit, user
    // profiles have neither.
    if (tab.fixedName != nullptr) {
      findWidget<QCheckBox>(form, "cbEnabled")->hide();
      // Without the Enabled column, keep the fields at their old width
      // instead of stretching across the header.
      auto* header = findWidget<QWidget>(form, "headerLayoutWidget");
      header->resize(361, header->height());
      auto* name = findWidget<QLineEdit>(form, "leProfileName");
      name->setReadOnly(true);
      name->setText(tab.fixedName);
    } else {
      auto* enabled = findWidget<QCheckBox>(form, "cbEnabled");
      connect(enabled, &QCheckBox::toggled, this, [this, tabIndex](bool value) { (spd->xmpBundle.*xmpTabs[tabIndex].header.setEnabled)(value); });

      auto* name = findWidget<QLineEdit>(form, "leProfileName");
      connect(name, &QLineEdit::editingFinished, this,
              [this, tabIndex, name] { (spd->xmpBundle.*xmpTabs[tabIndex].header.setName)(name->text().toStdString()); });
    }

    // Profile
    connectProfile(form, profile);
    connectCASLatencies(form, profile);

    connect(findWidget<QCheckBox>(form, "cbDynamicMemBoost"), &QCheckBox::toggled, this,
            [profile](bool value) { profile().setIntelDynamicMemoryBoost(value); });
    connect(findWidget<QCheckBox>(form, "cbRealTimeMemOC"), &QCheckBox::toggled, this,
            [profile](bool value) { profile().setRealTimeMemoryFrequencyOC(value); });
    connect(findWidget<QComboBox>(form, "cbCommandRate"), &QComboBox::currentIndexChanged, this,
            [profile](int index) { profile().setCommandRate(indexToCommandRate(index)); });
  }
}

XMP3_Profile& MainWindow::xmpProfile(const XMPTab& tab) {
  return spd->xmpBundle.*tab.profile;
}

void MainWindow::reloadXMPTabs() {
  for (const XMPTab& tab : xmpTabs) {
    reloadXMPTab(tab);
  }
}

void MainWindow::reloadXMPTab(const XMPTab& tab) {
  if (tab.overlapsEXPO && spd->isEXPOPresent()) {
    return;
  }

  QWidget*   form = tab.form;
  const auto blocked = blockSignalsIn(form);

  if (tab.header.isEnabled != nullptr) {
    findWidget<QLineEdit>(form, "leProfileName")->setText(QString::fromStdString((spd->xmpBundle.*tab.header.getName)()));
    findWidget<QCheckBox>(form, "cbEnabled")->setChecked((spd->xmpBundle.*tab.header.isEnabled)());
  }

  XMP3_Profile& profile = xmpProfile(tab);
  reloadProfile(form, profile);
  reloadCASLatencies(form, profile);

  findWidget<QCheckBox>(form, "cbDynamicMemBoost")->setChecked(profile.getIntelDynamicMemoryBoost());
  findWidget<QCheckBox>(form, "cbRealTimeMemOC")->setChecked(profile.getRealTimeMemoryFrequencyOC());
  findWidget<QComboBox>(form, "cbCommandRate")->setCurrentIndex(commandRateToIndex(profile.getCommandRate()));
}

void MainWindow::wipeXMPProfile(const XMPTab& tab) {
  if (tab.header.setEnabled != nullptr) {
    (spd->xmpBundle.*tab.header.setEnabled)(false);
  }
  xmpProfile(tab).wipeProfile();
  reloadXMPTab(tab);
}

void MainWindow::loadSampleXMPProfile(const XMPTab& tab) {
  if (tab.header.setEnabled != nullptr) {
    (spd->xmpBundle.*tab.header.setEnabled)(true);
  }
  xmpProfile(tab).resetProfile();
  reloadXMPTab(tab);
}

void MainWindow::importXMPProfile(const XMPTab& tab) {
  if (spd == nullptr || (tab.overlapsEXPO && spd->isEXPOPresent())) {
    return;
  }

  const std::optional<XMP_ProfileStruct> profile = readXMPProfileFile();
  if (!profile) {
    return;
  }
  xmpProfile(tab).import(*profile);
  reloadXMPTab(tab);
}

void MainWindow::exportXMPProfile(const XMPTab& tab) {
  if (spd == nullptr || (tab.overlapsEXPO && spd->isEXPOPresent())) {
    return;
  }

  writeXMPProfileFile(xmpProfile(tab).getCopy());
}

// XMP > Copy EXPO profile to XMP > "EXPO <n> to <XMP tab>", for the XMP
// profiles that never share their bytes with the EXPO block.
void MainWindow::setupCopyEXPOToXMPMenu() {
  copyEXPOToXMPMenu = new QMenu(tr("Copy EXPO profile to XMP"), ui->menuXMP);
  ui->menuXMP->addSeparator();
  ui->menuXMP->addMenu(copyEXPOToXMPMenu);
  for (size_t targetIndex = 0; targetIndex < xmpTabs.size(); targetIndex++) {
    if (xmpTabs[targetIndex].overlapsEXPO) {
      continue;
    }
    for (const EXPOTab& source : expoTabs) {
      QAction*     action = copyEXPOToXMPMenu->addAction(tr("%1 to %2").arg(tabTitle(source.tab), tabTitle(xmpTabs[targetIndex].tab)));
      EXPO_Profile EXPO_Bundle::*profile = source.profile;
      connect(action, &QAction::triggered, this, [this, targetIndex, profile] { copyEXPOToXMP(xmpTabs[targetIndex], profile); });
    }
    copyEXPOToXMPMenu->addSeparator();
  }
}

void MainWindow::copyEXPOToXMP(const XMPTab& target, EXPO_Profile EXPO_Bundle::*source) {
  if (spd == nullptr || !checkEXPOPresent()) {
    return;
  }

  try {
    xmpProfile(target).import(xmpProfileFromEXPO((spd->expoBundle.*source).getCopy()));
  } catch (const std::invalid_argument& error) {
    showError(tr("Couldn't copy the EXPO profile."), error);
    return;
  }
  reloadUI();
}
