#include <QSignalBlocker>
#include <vector>

#include "./ui_expoprofilewidget.h"
#include "./ui_mainwindow.h"
#include "mainwindow.h"
#include "profiletab.h"

using namespace ddr5_structs;

using namespace profiletab;

void MainWindow::setupEXPOTabs() {
  using B = EXPO_Bundle;
  expoTabs = {
      {.profile = &B::profile1,
       .isEnabled = &B::isEXPO1Enabled,
       .setEnabled = &B::setEXPO1Enabled,
       .hasOptionalTimings = &B::hasEXPO1OptionalTimings,
       .setOptionalTimings = &B::setEXPO1OptionalTimings,
       .tab = ui->tabEXPO1,
       .exportProfile = ui->actionExportEXPOProfile1,
       .importProfile = ui->actionImportEXPOProfile1},
      {.profile = &B::profile2,
       .isEnabled = &B::isEXPO2Enabled,
       .setEnabled = &B::setEXPO2Enabled,
       .hasOptionalTimings = &B::hasEXPO2OptionalTimings,
       .setOptionalTimings = &B::setEXPO2OptionalTimings,
       .tab = ui->tabEXPO2,
       .exportProfile = ui->actionExportEXPOProfile2,
       .importProfile = ui->actionImportEXPOProfile2},
  };

  for (size_t tabIndex = 0; tabIndex < expoTabs.size(); tabIndex++) {
    EXPOTab& tab = expoTabs[tabIndex];
    tab.form = addProfileForm<Ui::EXPOProfileWidget>(tab.tab);
    Accessor<EXPO_Profile> profile = [this, tabIndex]() -> EXPO_Profile& { return expoProfile(expoTabs[tabIndex]); };

    connect(tab.exportProfile, &QAction::triggered, this, [this, tabIndex] { exportEXPOProfile(expoTabs[tabIndex]); });
    connect(tab.importProfile, &QAction::triggered, this, [this, tabIndex] { importEXPOProfile(expoTabs[tabIndex]); });

    connect(findWidget<QCheckBox>(tab.form, "cbEnabled"), &QCheckBox::toggled, this,
            [this, tabIndex](bool value) { (spd->expoBundle.*expoTabs[tabIndex].setEnabled)(value); });
    connect(findWidget<QCheckBox>(tab.form, "cbOptionalTimings"), &QCheckBox::toggled, this,
            [this, tabIndex](bool value) { (spd->expoBundle.*expoTabs[tabIndex].setOptionalTimings)(value); });

    connectProfile(tab.form, profile);
  }

  // "Copy XMP profile to EXPO profile" actions
  using X = XMP3_Bundle;
  const struct {
    QAction*     action;
    size_t       expo;
    XMP3_Profile X::*xmp;
    bool (X::*isAvailable)() const;
  } copyActions[] = {
      {ui->actionCopyXMP1ToExpo1,  0, &X::profile1,     &X::isXMP1Enabled    },
      {ui->actionCopyXMP2ToExpo1,  0, &X::profile2,     &X::isXMP2Enabled    },
      {ui->actionCopyXMPU2ToExpo1, 0, &X::profileUser2, &X::isXMPUser2Present},
      {ui->actionCopyXMP1ToExpo2,  1, &X::profile1,     &X::isXMP1Enabled    },
      {ui->actionCopyXMP2ToExpo2,  1, &X::profile2,     &X::isXMP2Enabled    },
      {ui->actionCopyXMPU2ToExpo2, 1, &X::profileUser2, &X::isXMPUser2Present},
  };

  for (const auto& copy : copyActions) {
    connect(copy.action, &QAction::triggered, this, [this, copy] { copyXMPToEXPO(expoTabs[copy.expo], copy.xmp, copy.isAvailable); });
  }
}

EXPO_Profile& MainWindow::expoProfile(const EXPOTab& tab) {
  return spd->expoBundle.*tab.profile;
}

void MainWindow::reloadEXPOTabs() {
  for (const EXPOTab& tab : expoTabs) {
    reloadEXPOTab(tab);
  }
}

void MainWindow::reloadEXPOTab(const EXPOTab& tab) {
  const auto blocked = blockSignalsIn(tab.form);
  if (spd->isEXPOPresent()) {
    findWidget<QCheckBox>(tab.form, "cbEnabled")->setChecked((spd->expoBundle.*tab.isEnabled)());
    findWidget<QCheckBox>(tab.form, "cbOptionalTimings")->setChecked((spd->expoBundle.*tab.hasOptionalTimings)());
    reloadProfile(tab.form, expoProfile(tab));
    return;
  }

  // Without an EXPO block, show an empty profile. (With signals live, those
  // zeros would be written into the EXPO region, which holds XMP profile 3
  // and user profile 1 in that case.)
  EXPO_ProfileStruct emptyBytes{};
  EXPO_Profile       empty(emptyBytes);
  findWidget<QCheckBox>(tab.form, "cbEnabled")->setChecked(false);
  findWidget<QCheckBox>(tab.form, "cbOptionalTimings")->setChecked(false);
  reloadProfile(tab.form, empty);
}

void MainWindow::importEXPOProfile(const EXPOTab& tab) {
  if (spd == nullptr || !checkEXPOPresent()) {
    return;
  }

  const std::optional<EXPO_ProfileStruct> profile = readEXPOProfileFile();
  if (!profile) {
    return;
  }
  expoProfile(tab).import(*profile);
  reloadEXPOTab(tab);
}

void MainWindow::exportEXPOProfile(const EXPOTab& tab) {
  if (spd != nullptr) {
    writeEXPOProfileFile(expoProfile(tab).getCopy());
  }
}

void MainWindow::copyXMPToEXPO(const EXPOTab& tab, XMP3_Profile XMP3_Bundle::*xmp, bool (XMP3_Bundle::*isAvailable)() const) {
  if (spd == nullptr) {
    return;
  }

  if (!checkEXPOPresent()) {
    return;
  }

  if ((spd->xmpBundle.*isAvailable)()) {
    expoProfile(tab).copyFromXMP((spd->xmpBundle.*xmp).getCopy());
    // The copy fills the optional timings too, so let the BIOS use them.
    (spd->expoBundle.*tab.setOptionalTimings)(true);
  }

  reloadUI();
}
