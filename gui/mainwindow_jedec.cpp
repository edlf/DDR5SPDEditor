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
  const unsigned short (DDR5SPD::*get)();
  void (DDR5SPD::*set)(const unsigned short);
  const unsigned short (DDR5SPD::*getTick)();
  void (DDR5SPD::*setTick)(const unsigned short);
  const unsigned short (DDR5SPD::*getLowerLimit)() = nullptr;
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

TimingEdit *timingEdit(QWidget *tab, const JEDECTiming &t) {
  return findWidget<TimingEdit>(tab, QString("timing_%1").arg(t.name));
}

}  // namespace

void MainWindow::setupJEDECTab() {
  setupSpeedBinMenu();

  Accessor<DDR5SPD> jedec = [this]() -> DDR5SPD & { return *spd; };

  connectCASLatencies(ui->tabJEDEC, jedec);
  connectVoltages(ui->tabJEDEC, jedec);

  for (const JEDECTiming &t : jedecTimings) {
    TimingEdit *edit = timingEdit(ui->tabJEDEC, t);

    auto restore = [this, t, edit] {
      edit->setTime((spd->*t.get)());
      edit->setTicks((spd->*t.getTick)());
    };

    connect(edit, &TimingEdit::timeChanged, this, [this, t, edit](int v) {
      (spd->*t.set)(v);
      edit->setTicks((spd->*t.getTick)());
    });
    connect(edit, &TimingEdit::ticksChanged, this, [this, t, edit](int v) {
      // Nothing to do if the entered count is what the SPD already holds.
      if (v == (spd->*t.getTick)()) {
        return;
      }
      // Ticks mean nothing without a cycle time; don't zero the timing.
      if (spd->getMinCycleTime() == 0) {
        edit->setTicks((spd->*t.getTick)());
        return;
      }
      (spd->*t.setTick)(v);
      // tRFC is stored in whole ns, so the result can round up a tick, even
      // past the box's maximum; then use the largest count that still fits.
      while ((spd->*t.getTick)() > edit->ticksMaximum() && (spd->*t.get)() > 0) {
        (spd->*t.set)((spd->*t.get)() - 1);
      }
      edit->setTime((spd->*t.get)());
      edit->setTicks((spd->*t.getTick)());
    });
    connect(edit, &TimingEdit::timeEditingFinished, this, restore);
    connect(edit, &TimingEdit::ticksEditingFinished, this, restore);

    if (t.getLowerLimit != nullptr) {
      connect(edit, &TimingEdit::lowerLimitChanged, this, [this, t](int v) { (spd->*t.setLowerLimit)(v); });
      connect(edit, &TimingEdit::lowerLimitEditingFinished, this,
              [this, t, edit] { edit->setLowerLimit((spd->*t.getLowerLimit)()); });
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

  for (const JEDECTiming &t : jedecTimings) {
    TimingEdit *edit = timingEdit(ui->tabJEDEC, t);
    edit->setTime((spd->*t.get)());
    edit->setTicks((spd->*t.getTick)());
    if (t.getLowerLimit != nullptr) {
      edit->setLowerLimit((spd->*t.getLowerLimit)());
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
