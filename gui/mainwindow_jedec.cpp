#include <QMenu>
#include <QMenuBar>
#include <vector>

#include "./ui_mainwindow.h"
#include "mainwindow.h"
#include "profiletab.h"
#include "timingedit.h"
#include "utilities.h"

using namespace profiletab;

namespace {

// Accessors behind one TimingEdit row (named timing_<name> in mainwindow.ui).
// The refresh timings are the single-rank (slr) values, stored in whole ns.
struct JEDECTiming {
  const char *name;
  unsigned short (DDR5SPD::*get)() const;
  void (DDR5SPD::*set)(const unsigned short);
  unsigned short (DDR5SPD::*getTick)() const;
  void (DDR5SPD::*setTick)(const unsigned short);
  unsigned short (DDR5SPD::*getLowerLimit)() const = nullptr;
  void (DDR5SPD::*setLowerLimit)(const unsigned short) = nullptr;
};

using S = DDR5SPD;

#define JEDEC_TIMING(t) {#t, &S::get##t, &S::set##t, &S::get##t##_tick, &S::set##t##_tick}
#define JEDEC_TIMING_LCLK(t) \
  {#t, &S::get##t, &S::set##t, &S::get##t##_tick, &S::set##t##_tick, &S::get##t##_lowerLimit, &S::set##t##_lowerLimit}

const std::vector<JEDECTiming> jedecTimings = {
    JEDEC_TIMING(tAA),
    JEDEC_TIMING(tRCD),
    JEDEC_TIMING(tRP),
    JEDEC_TIMING(tRAS),
    JEDEC_TIMING(tRC),
    JEDEC_TIMING(tWR),
    {"tRFC1", &S::gettRFC1_slr, &S::settRFC1_slr, &S::gettRFC1_slr_tick, &S::settRFC1_slr_tick},
    {"tRFC2", &S::gettRFC2_slr, &S::settRFC2_slr, &S::gettRFC2_slr_tick, &S::settRFC2_slr_tick},
    {"tRFC", &S::gettRFCsb_slr, &S::settRFCsb_slr, &S::gettRFCsb_slr_tick, &S::settRFCsb_slr_tick},
    JEDEC_TIMING_LCLK(tRRD_L),
    JEDEC_TIMING_LCLK(tCCD_L),
    JEDEC_TIMING_LCLK(tCCD_L_WR),
    JEDEC_TIMING_LCLK(tCCD_L_WR2),
    JEDEC_TIMING_LCLK(tFAW),
    JEDEC_TIMING_LCLK(tCCD_L_WTR),
    JEDEC_TIMING_LCLK(tCCD_S_WTR),
    JEDEC_TIMING_LCLK(tRTP),
};

#undef JEDEC_TIMING
#undef JEDEC_TIMING_LCLK

TimingEdit *timingEdit(QWidget *tab, const JEDECTiming &timing) {
  return findWidget<TimingEdit>(tab, QString("timing_%1").arg(timing.name));
}

}  // namespace

void MainWindow::setupJEDECTab() {
  setupSpeedBinMenu();

  Accessor<DDR5SPD> jedec = [this]() -> DDR5SPD & { return *spd; };

  connectCASLatencies(ui->tabJEDEC, jedec);
  connectVoltages(ui->tabJEDEC, jedec);

  for (const JEDECTiming &timing : jedecTimings) {
    TimingEdit *edit = timingEdit(ui->tabJEDEC, timing);

    auto restore = [this, timing, edit] {
      edit->setTime(((*spd).*timing.get)());
      edit->setTicks(((*spd).*timing.getTick)());
    };

    connect(edit, &TimingEdit::timeChanged, this, [this, timing, edit](int value) {
      ((*spd).*timing.set)(value);
      edit->setTicks(((*spd).*timing.getTick)());
    });
    connect(edit, &TimingEdit::ticksChanged, this, [this, timing, edit](int value) {
      // Nothing to do if the entered count is what the SPD already holds.
      if (value == ((*spd).*timing.getTick)()) {
        return;
      }
      // Ticks mean nothing without a cycle time; don'timing zero the timing.
      if (spd->getMinCycleTime() == 0) {
        edit->setTicks(((*spd).*timing.getTick)());
        return;
      }
      ((*spd).*timing.setTick)(value);
      // tRFC is stored in whole ns, so the result can round up a tick, even
      // past the box's maximum; then use the largest count that still fits.
      while (((*spd).*timing.getTick)() > edit->ticksMaximum() && ((*spd).*timing.get)() > 0) {
        ((*spd).*timing.set)(((*spd).*timing.get)() - 1);
      }
      edit->setTime(((*spd).*timing.get)());
      edit->setTicks(((*spd).*timing.getTick)());
    });
    connect(edit, &TimingEdit::timeEditingFinished, this, restore);
    connect(edit, &TimingEdit::ticksEditingFinished, this, restore);

    if (timing.getLowerLimit != nullptr) {
      connect(edit, &TimingEdit::lowerLimitChanged, this, [this, timing](int value) { ((*spd).*timing.setLowerLimit)(value); });
      connect(edit, &TimingEdit::lowerLimitEditingFinished, this,
              [this, timing, edit] { edit->setLowerLimit(((*spd).*timing.getLowerLimit)()); });
    }
  }
}

void MainWindow::reloadJEDECTab() {
  const auto blocked = blockSignalsIn(ui->tabJEDEC);
  ui->spinMinCycleTime->setValue(spd->getMinCycleTime());
  ui->spinMaxCycleTime->setValue(spd->getMaxCycleTime());

  QString frequencyStr = QString::number(spd->getFrequency()) + " MHz";
  QString mtStr = QString::number(spd->getMT()) + " MT/s";

  ui->labelFrequencyValue->setText(frequencyStr);
  ui->labelMTValue->setText(mtStr);

  reloadCASLatencies(ui->tabJEDEC, *spd);

  for (const JEDECTiming &timing : jedecTimings) {
    TimingEdit *edit = timingEdit(ui->tabJEDEC, timing);
    edit->setTime(((*spd).*timing.get)());
    edit->setTicks(((*spd).*timing.getTick)());
    if (timing.getLowerLimit != nullptr) {
      edit->setLowerLimit(((*spd).*timing.getLowerLimit)());
    }
  }

  reloadVoltages(ui->tabJEDEC, *spd);
}

void MainWindow::on_spinMinCycleTime_valueChanged(int value) {
  if (value == spd->getMinCycleTime()) {
    return;
  }

  spd->setMinCycleTime(value);
  QString frequencyStr = QString::number(spd->getFrequency()) + " MHz";
  QString mtStr = QString::number(spd->getMT()) + " MT/s";

  ui->labelFrequencyValue->setText(frequencyStr);
  ui->labelMTValue->setText(mtStr);
}

void MainWindow::on_spinMaxCycleTime_valueChanged(int value) {
  if (value == spd->getMaxCycleTime()) {
    return;
  }

  spd->setMaxCycleTime(value);
  QString frequencyStr = QString::number(spd->getFrequency()) + " MHz";
  QString mtStr = QString::number(spd->getMT()) + " MT/s";

  ui->labelFrequencyValue->setText(frequencyStr);
  ui->labelMTValue->setText(mtStr);
}

void MainWindow::on_spinMinCycleTime_editingFinished() {
  ui->spinMinCycleTime->setValue(spd->getMinCycleTime());
  QString frequencyStr = QString::number(spd->getFrequency()) + " MHz";
  QString mtStr = QString::number(spd->getMT()) + " MT/s";

  ui->labelFrequencyValue->setText(frequencyStr);
  ui->labelMTValue->setText(mtStr);
}

void MainWindow::on_spinMaxCycleTime_editingFinished() {
  ui->spinMaxCycleTime->setValue(spd->getMaxCycleTime());
  QString frequencyStr = QString::number(spd->getFrequency()) + " MHz";
  QString mtStr = QString::number(spd->getMT()) + " MT/s";

  ui->labelFrequencyValue->setText(frequencyStr);
  ui->labelMTValue->setText(mtStr);
}


// JEDEC > Load speed bin > DDR5-<grade> > <bin>: every standard bin from
// JESD400-5D section 9, monolithic first, then 3DS.
void MainWindow::setupSpeedBinMenu() {
  using namespace ddr5_speedbins;

  jedecMenu = new QMenu(tr("JEDEC"), this);
  ui->menubar->insertMenu(ui->menuXMP->menuAction(), jedecMenu);
  QMenu *binMenu = jedecMenu->addMenu(tr("Load speed bin"));

  QMenu *gradeMenu = nullptr;
  unsigned short grade = 0;
  bool threeDS = false;
  for (const SpeedBin &bin : speedBins()) {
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
    QAction *action = gradeMenu->addAction(tr("%1: CL%2, tAA %3 ns").arg(name).arg(cl).arg(bin.tAA / 1000.0, 0, 'f', 3));
    connect(action, &QAction::triggered, this, [this, &bin] { loadSpeedBin(bin); });
  }
}

void MainWindow::loadSpeedBin(const ddr5_speedbins::SpeedBin &bin) {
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
