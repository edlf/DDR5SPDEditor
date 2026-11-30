#include <vector>

#include "./ui_mainwindow.h"
#include "mainwindow.h"
#include "profiletab.h"
#include "timingedit.h"

using namespace profiletab;

namespace {

// Accessors behind one TimingEdit row (named timing_<name> in mainwindow.ui).
// Unlike the XMP and EXPO tabs, ticks are editable here. setTick is null for
// the refresh timings, whose tick count can't be edited yet.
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
    {"tRFC1", &S::gettRFC1_slr, &S::settRFC1_slr, &S::gettRFC1_slr_tick, nullptr},
    {"tRFC2", &S::gettRFC2_slr, &S::settRFC2_slr, &S::gettRFC2_slr_tick, nullptr},
    {"tRFC", &S::gettRFCsb_slr, &S::settRFCsb_slr, &S::gettRFCsb_slr_tick, nullptr},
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
      // Also fires when the time change above updates the ticks; ignore that echo.
      if (t.setTick == nullptr || v == (spd->*t.getTick)()) {
        return;
      }
      (spd->*t.setTick)(v);
      edit->setTime((spd->*t.get)());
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
