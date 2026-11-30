#include <QMenu>
#include <QMenuBar>
#include <vector>

#include "./ui_mainwindow.h"
#include "mainwindow.h"
#include "profiletab.h"
#include "utilities.h"

using namespace profiletab;

void MainWindow::setupJEDECTab() {
  setupSpeedBinMenu();

  Accessor<DDR5SPD> jedec = [this]() -> DDR5SPD& { return *spd; };

  connectCASLatencies(ui->tabJEDEC, jedec);
  connectVoltages(ui->tabJEDEC, jedec);
  connectTimings(ui->tabJEDEC, jedec);
}

void MainWindow::reloadJEDECTab() {
  const auto blocked = blockSignalsIn(ui->tabJEDEC);
  ui->spinMinCycleTime->setValue(spd->getMinCycleTime());
  ui->spinMaxCycleTime->setValue(spd->getMaxCycleTime());

  showJEDECFrequency();

  reloadCASLatencies(ui->tabJEDEC, *spd);

  reloadTimings(ui->tabJEDEC, *spd);
  reloadVoltages(ui->tabJEDEC, *spd);
}

void MainWindow::showJEDECFrequency() {
  ui->labelFrequencyValue->setText(QString::number(spd->getFrequency()) + " MHz");
  ui->labelMTValue->setText(QString::number(spd->getMT()) + " MT/s");
}

void MainWindow::on_spinMinCycleTime_valueChanged(int value) {
  if (value == spd->getMinCycleTime()) {
    return;
  }

  spd->setMinCycleTime(value);
  showJEDECFrequency();
  reloadTicks(ui->tabJEDEC, *spd);
}

void MainWindow::on_spinMaxCycleTime_valueChanged(int value) {
  if (value == spd->getMaxCycleTime()) {
    return;
  }

  spd->setMaxCycleTime(value);
  showJEDECFrequency();
}

void MainWindow::on_spinMinCycleTime_editingFinished() {
  ui->spinMinCycleTime->setValue(spd->getMinCycleTime());
  showJEDECFrequency();
}

void MainWindow::on_spinMaxCycleTime_editingFinished() {
  ui->spinMaxCycleTime->setValue(spd->getMaxCycleTime());
  showJEDECFrequency();
}

// JEDEC > Load speed bin > DDR5-<grade> > <bin>: every standard bin from
// JESD400-5D section 9, monolithic first, then 3DS.
void MainWindow::setupSpeedBinMenu() {
  using namespace ddr5_speedbins;

  jedecMenu = new QMenu(tr("JEDEC"), this);
  ui->menubar->insertMenu(ui->menuXMP->menuAction(), jedecMenu);
  QMenu* binMenu = jedecMenu->addMenu(tr("Load speed bin"));

  QMenu*         gradeMenu = nullptr;
  unsigned short grade = 0;
  bool           threeDS = false;
  for (const SpeedBin& bin : speedBins()) {
    if (bin.grade != grade) {
      grade = bin.grade;
      threeDS = false;
      gradeMenu = binMenu->addMenu(QString("DDR5-%1").arg(grade));
    }
    if (bin.package == SpeedBinPackage::ThreeDS && !threeDS) {
      threeDS = true;
      gradeMenu->addSeparator();
    }

    // CAS latencies are even: round tAA's clock count up to the next even CL.
    unsigned short cl = utilities::TimeToTicksDDR5(bin.tAA, bin.tCKmin);
    cl += cl % 2;
    const QString name = bin.package == SpeedBinPackage::ThreeDS ? QString("%1 3DS").arg(bin.name) : QString(bin.name);
    QAction*      action = gradeMenu->addAction(tr("%1: CL%2, tAA %3 ns").arg(name).arg(cl).arg(bin.tAA / 1000.0, 0, 'f', 3));
    connect(action, &QAction::triggered, this, [this, &bin] { loadSpeedBin(bin); });
  }
}

void MainWindow::loadSpeedBin(const ddr5_speedbins::SpeedBin& bin) {
  using namespace ddr5_speedbins;
  if (spd == nullptr) {
    return;
  }

  const SpeedBinResult result = applySpeedBin(*spd, bin);
  reloadUI();

  const QString name = QString("DDR5-%1 %2").arg(bin.name, bin.package == SpeedBinPackage::ThreeDS ? "3DS" : "").trimmed();
  ui->statusbar->showMessage(tr("Loaded JEDEC speed bin %1 (%2 page tRRD_L and tFAW).").arg(name, result.twoKPage ? "2K" : "1K"), 0);
  if (!result.refreshTimingsSet) {
    QMessageBox::warning(this, appName,
                         tr("Loaded %1, but the JEDEC tables have no refresh times (tRFC) for this module's density, "
                            "so tRFC1, tRFC2 and tRFCsb were left unchanged. Only 8, 16, 24 and 32 Gb dies are listed.")
                             .arg(name));
  }
}
