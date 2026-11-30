#include <QMenu>
#include <QMenuBar>
#include <vector>

#include "./ui_mainwindow.h"
#include "mainwindow.h"
#include "profiletab.h"
#include "utilities.h"

using namespace profiletab;

void MainWindow::setupJEDECTab() {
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
