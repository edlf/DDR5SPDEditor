#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>

#include "./ui_mainwindow.h"
#include "mainwindow.h"
#include "utilities.h"

using namespace ddr5_speedbins;

namespace {

QString speedBinName(const SpeedBin& bin) {
  return bin.package == SpeedBinPackage::ThreeDS ? QString("%1 3DS").arg(bin.name) : QString(bin.name);
}

}  // namespace

// JEDEC > Load speed bin, and XMP/EXPO > Load JEDEC speed bin > <profile>.
void MainWindow::setupSpeedBinMenus() {
  jedecMenu = new QMenu(tr("JEDEC"), this);
  ui->menubar->insertMenu(ui->menuXMP->menuAction(), jedecMenu);
  addSpeedBinMenu(jedecMenu->addMenu(tr("Load speed bin")), [this](const SpeedBin& bin) { loadSpeedBin(bin); });

  auto* xmpBins = new QMenu(tr("Load JEDEC speed bin"), ui->menuXMP);
  ui->menuXMP->insertMenu(ui->menuImport_XMP_profile_to->menuAction(), xmpBins);
  for (size_t tabIndex = 0; tabIndex < xmpTabs.size(); tabIndex++) {
    QMenu* profileMenu = xmpBins->addMenu(tabTitle(xmpTabs[tabIndex].tab));
    xmpTabs[tabIndex].actions.loadSpeedBin = profileMenu->menuAction();
    addSpeedBinMenu(profileMenu, [this, tabIndex](const SpeedBin& bin) { loadSpeedBinIntoXMP(xmpTabs[tabIndex], bin); });
  }

  auto* expoBins = new QMenu(tr("Load JEDEC speed bin"), ui->menuEXPO);
  ui->menuEXPO->insertMenu(ui->menuImport_EXPO_profile_to->menuAction(), expoBins);
  for (size_t tabIndex = 0; tabIndex < expoTabs.size(); tabIndex++) {
    QMenu* profileMenu = expoBins->addMenu(tabTitle(expoTabs[tabIndex].tab));
    expoTabs[tabIndex].loadSpeedBin = profileMenu->menuAction();
    addSpeedBinMenu(profileMenu, [this, tabIndex](const SpeedBin& bin) { loadSpeedBinIntoEXPO(expoTabs[tabIndex], bin); });
  }
}

// <menu> > DDR5-<grade> > <bin>: every standard bin from JESD400-5D section 9,
// monolithic first, then 3DS.
void MainWindow::addSpeedBinMenu(QMenu* menu, const SpeedBinLoader& load) {
  QMenu*         gradeMenu = nullptr;
  unsigned short grade = 0;
  bool           threeDS = false;
  for (const SpeedBin& bin : speedBins()) {
    if (bin.grade != grade) {
      grade = bin.grade;
      threeDS = false;
      gradeMenu = menu->addMenu(QString("DDR5-%1").arg(grade));
    }
    if (bin.package == SpeedBinPackage::ThreeDS && !threeDS) {
      threeDS = true;
      gradeMenu->addSeparator();
    }

    // CAS latencies are even: round tAA's clock count up to the next even CL.
    unsigned short cl = utilities::TimeToTicksDDR5(bin.tAA, bin.tCKmin);
    cl += cl % 2;
    QAction* action = gradeMenu->addAction(tr("%1: CL%2, tAA %3 ns").arg(speedBinName(bin)).arg(cl).arg(bin.tAA / 1000.0, 0, 'f', 3));
    connect(action, &QAction::triggered, this, [load, &bin] { load(bin); });
  }
}

void MainWindow::loadSpeedBin(const SpeedBin& bin) {
  const SpeedBinResult result = applySpeedBin(*spd, bin);
  reloadUI();
  showSpeedBinResult(bin, result);
}

void MainWindow::loadSpeedBinIntoXMP(const XMPTab& tab, const SpeedBin& bin) {
  const SpeedBinResult result = applySpeedBin(xmpProfile(tab), bin, *spd);
  reloadUI();
  showSpeedBinResult(bin, result);
}

void MainWindow::loadSpeedBinIntoEXPO(const EXPOTab& tab, const SpeedBin& bin) {
  const SpeedBinResult result = applySpeedBin(expoProfile(tab), bin, *spd);
  // The bin fills the optional timings too, so let the BIOS use them.
  (spd->expoBundle.*tab.setOptionalTimings)(true);
  reloadUI();
  showSpeedBinResult(bin, result);
}

void MainWindow::showSpeedBinResult(const SpeedBin& bin, const SpeedBinResult& result) {
  const QString name = QString("DDR5-%1").arg(speedBinName(bin));
  ui->statusbar->showMessage(tr("Loaded JEDEC speed bin %1 (%2 page tRRD_L and tFAW).").arg(name, result.twoKPage ? "2K" : "1K"), 0);
  if (!result.refreshTimingsSet) {
    QMessageBox::warning(this, appName,
                         tr("Loaded %1, but the JEDEC tables have no refresh times (tRFC) for this module's density, "
                            "so tRFC1, tRFC2 and tRFCsb were left unchanged. Only 8, 16, 24 and 32 Gb dies are listed.")
                             .arg(name));
  }
}

QString MainWindow::tabTitle(const QWidget* tab) const {
  return ui->tabWidget->tabText(ui->tabWidget->indexOf(tab));
}
