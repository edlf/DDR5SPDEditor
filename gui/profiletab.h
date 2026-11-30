#ifndef PROFILETAB_H
#define PROFILETAB_H

// Shared wiring for the profile editor tabs.
//
// Every XMP tab is an instance of xmpprofilewidget.ui and every EXPO tab an
// instance of expoprofilewidget.ui, so widget names repeat from tab to tab.
// These helpers look widgets up by name under one tab's root widget and
// connect them to the matching getter/setter of the profile class.

#include <QCheckBox>
#include <QLabel>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QString>
#include <QVBoxLayout>
#include <functional>
#include <vector>

#include "caslatencyedit.h"
#include "ddr5spd.h"
#include "expo.h"
#include "timingedit.h"
#include "timingticks.h"
#include "xmp3.h"

namespace profiletab {

// Blocks signals from root and everything inside it until the result goes out
// of scope. Reloading a tab only shows the SPD's values; with signals live,
// a widget changing state would write a value back (e.g. ticking an "Enabled"
// box can set more bits than the ones it was showing).
inline std::vector<QSignalBlocker> blockSignalsIn(QObject* root) {
  std::vector<QSignalBlocker> blockers;
  blockers.emplace_back(root);
  for (QObject* child : root->findChildren<QObject*>()) {
    blockers.emplace_back(child);
  }
  return blockers;
}

// A missing widget means the .ui file and this code disagree on a name; fail
// loudly at startup rather than crash later on a null pointer.
// Fill a tab page with its own instance of a uic form, e.g.
// Ui::XMPProfileWidget, and return the form's root widget.
template <class Form>
QWidget* addProfileForm(QWidget* page) {
  auto* form = new QWidget(page);
  Form().setupUi(form);
  auto* layout = new QVBoxLayout(page);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->addWidget(form);
  return form;
}

template <class W>
W* findWidget(QObject* root, const QString& name) {
  W* widget = root->findChild<W*>(name);
  if (widget == nullptr) {
    qFatal("Widget not found: %s", qPrintable(name));
  }
  return widget;
}

// Profile getter/setter pair for one voltage spin box.
template <class P>
struct Voltage {
  const char* widget;
  unsigned short (P::*get)() const;
  void (P::*set)(const unsigned short);
};

// Profile accessors for one timing, shown by the TimingEdit named
// timing_<name>. Lower limits only exist in XMP profiles.
template <class P>
struct Timing {
  const char*    name;
  TimingField<P> time;
  unsigned short (P::*getLowerLimit)() const = nullptr;
  void (P::*setLowerLimit)(const unsigned short) = nullptr;
};

template <class P>
const std::vector<Voltage<P>>& voltages();

template <class P>
const std::vector<Timing<P>>& timings();

#define PROFILETAB_TIMING(t) \
  { #t, {&P::get##t, &P::set##t}, nullptr, nullptr }
#define PROFILETAB_REFRESH_TIMING(t) \
  { #t, {&P::get##t, &P::set##t, TimeUnit::Nanoseconds}, nullptr, nullptr }
#define PROFILETAB_TIMING_LCLK(t) \
  { #t, {&P::get##t, &P::set##t}, &P::get##t##_lowerLimit, &P::set##t##_lowerLimit }

template <>
inline const std::vector<Voltage<XMP3_Profile>>& voltages<XMP3_Profile>() {
  using P = XMP3_Profile;
  static const std::vector<Voltage<P>> list = {
      {"sbVDD",      &P::getVDD,      &P::setVDD     },
      {"sbVDDQ",     &P::getVDDQ,     &P::setVDDQ    },
      {"sbVPP",      &P::getVPP,      &P::setVPP     },
      {"sbVmemctrl", &P::getVMEMCtrl, &P::setVMEMCtrl},
  };
  return list;
}

template <>
inline const std::vector<Voltage<EXPO_Profile>>& voltages<EXPO_Profile>() {
  using P = EXPO_Profile;
  static const std::vector<Voltage<P>> list = {
      {"sbVDD",  &P::getVDD,  &P::setVDD },
      {"sbVDDQ", &P::getVDDQ, &P::setVDDQ},
      {"sbVPP",  &P::getVPP,  &P::setVPP },
  };
  return list;
}

template <>
inline const std::vector<Voltage<DDR5SPD>>& voltages<DDR5SPD>() {
  using P = DDR5SPD;
  static const std::vector<Voltage<P>> list = {
      {"sbVDD_JEDEC",  &P::getVDD,  &P::setVDD },
      {"sbVDDQ_JEDEC", &P::getVDDQ, &P::setVDDQ},
      {"sbVPP_JEDEC",  &P::getVPP,  &P::setVPP },
  };
  return list;
}

template <>
inline const std::vector<Timing<XMP3_Profile>>& timings<XMP3_Profile>() {
  using P = XMP3_Profile;
  static const std::vector<Timing<P>> list = {
      PROFILETAB_TIMING(tAA),
      PROFILETAB_TIMING(tRCD),
      PROFILETAB_TIMING(tRP),
      PROFILETAB_TIMING(tRAS),
      PROFILETAB_TIMING(tRC),
      PROFILETAB_TIMING(tWR),
      PROFILETAB_REFRESH_TIMING(tRFC1),
      PROFILETAB_REFRESH_TIMING(tRFC2),
      PROFILETAB_REFRESH_TIMING(tRFC),
      PROFILETAB_TIMING_LCLK(tRRD_L),
      PROFILETAB_TIMING_LCLK(tCCD_L),
      PROFILETAB_TIMING_LCLK(tCCD_L_WR),
      PROFILETAB_TIMING_LCLK(tCCD_L_WR2),
      PROFILETAB_TIMING_LCLK(tFAW),
      PROFILETAB_TIMING_LCLK(tCCD_L_WTR),
      PROFILETAB_TIMING_LCLK(tCCD_S_WTR),
      PROFILETAB_TIMING_LCLK(tRTP),
  };
  return list;
}

template <>
inline const std::vector<Timing<EXPO_Profile>>& timings<EXPO_Profile>() {
  using P = EXPO_Profile;
  static const std::vector<Timing<P>> list = {
      PROFILETAB_TIMING(tAA),          PROFILETAB_TIMING(tRCD),   PROFILETAB_TIMING(tRP),           PROFILETAB_TIMING(tRAS),
      PROFILETAB_TIMING(tRC),          PROFILETAB_TIMING(tWR),    PROFILETAB_REFRESH_TIMING(tRFC1), PROFILETAB_REFRESH_TIMING(tRFC2),
      PROFILETAB_REFRESH_TIMING(tRFC), PROFILETAB_TIMING(tRRD_L), PROFILETAB_TIMING(tCCD_L),        PROFILETAB_TIMING(tCCD_L_WR),
      PROFILETAB_TIMING(tCCD_L_WR2),   PROFILETAB_TIMING(tFAW),   PROFILETAB_TIMING(tCCD_L_WTR),    PROFILETAB_TIMING(tCCD_S_WTR),
      PROFILETAB_TIMING(tRTP),
  };
  return list;
}

// The JEDEC tab shows the single-rank (slr) refresh timings.
template <>
inline const std::vector<Timing<DDR5SPD>>& timings<DDR5SPD>() {
  using P = DDR5SPD;
  static const std::vector<Timing<P>> list = {
      PROFILETAB_TIMING(tAA),
      PROFILETAB_TIMING(tRCD),
      PROFILETAB_TIMING(tRP),
      PROFILETAB_TIMING(tRAS),
      PROFILETAB_TIMING(tRC),
      PROFILETAB_TIMING(tWR),
      {"tRFC1", {&P::gettRFC1_slr, &P::settRFC1_slr, TimeUnit::Nanoseconds}  },
      {"tRFC2", {&P::gettRFC2_slr, &P::settRFC2_slr, TimeUnit::Nanoseconds}  },
      {"tRFC",  {&P::gettRFCsb_slr, &P::settRFCsb_slr, TimeUnit::Nanoseconds}},
      PROFILETAB_TIMING_LCLK(tRRD_L),
      PROFILETAB_TIMING_LCLK(tCCD_L),
      PROFILETAB_TIMING_LCLK(tCCD_L_WR),
      PROFILETAB_TIMING_LCLK(tCCD_L_WR2),
      PROFILETAB_TIMING_LCLK(tFAW),
      PROFILETAB_TIMING_LCLK(tCCD_L_WTR),
      PROFILETAB_TIMING_LCLK(tCCD_S_WTR),
      PROFILETAB_TIMING_LCLK(tRTP),
  };
  return list;
}

#undef PROFILETAB_TIMING
#undef PROFILETAB_REFRESH_TIMING
#undef PROFILETAB_TIMING_LCLK

// Profiles are reached through an accessor because MainWindow replaces its
// DDR5SPD object (and with it every profile) when a file is reloaded.
template <class P>
using Accessor = std::function<P&()>;

// Voltage spin boxes: write on change, snap back to the stored value when
// editing finishes (the setter may round).
template <class P>
void connectVoltages(QObject* root, Accessor<P> profile) {
  for (const auto& voltage : voltages<P>()) {
    auto* box = findWidget<QSpinBox>(root, voltage.widget);
    QObject::connect(box, &QSpinBox::valueChanged, root, [=](int value) { (profile().*voltage.set)(value); });
    QObject::connect(box, &QSpinBox::editingFinished, root, [=] { box->setValue((profile().*voltage.get)()); });
  }
}

template <class P>
void reloadVoltages(QObject* root, P& profile) {
  for (const auto& voltage : voltages<P>()) {
    findWidget<QSpinBox>(root, voltage.widget)->setValue((profile.*voltage.get)());
  }
}

// Each tab's CAS latency grid is a CASLatencyEdit named "casLatencies".
template <class P>
void connectCASLatencies(QObject* root, Accessor<P> profile) {
  auto* latencies = findWidget<CASLatencyEdit>(root, "casLatencies");
  QObject::connect(latencies, &CASLatencyEdit::supportedChanged, root, [=](int cl, bool supported) { profile().setCLSupported(cl, supported); });
}

template <class P>
void reloadCASLatencies(QObject* root, P& profile) {
  auto* latencies = findWidget<CASLatencyEdit>(root, "casLatencies");
  for (int cl = CASLatencyEdit::minCL; cl <= CASLatencyEdit::maxCL; cl += 2) {
    latencies->setSupported(cl, profile.getCLSupported(cl));
  }
}

template <class P>
TimingEdit* timingEdit(QObject* root, const Timing<P>& timing) {
  return findWidget<TimingEdit>(root, QString("timing_%1").arg(timing.name));
}

// Tick counts depend on both the timing and the minimum cycle time.
template <class P>
void reloadTicks(QObject* root, P& profile) {
  for (const auto& timing : timings<P>()) {
    TimingEdit* edit = timingEdit(root, timing);
    edit->setTicks(ticksOf(profile, timing.time));
    edit->setTicksEditable(profile.getMinCycleTime() != 0);
  }
}

template <class P>
void connectTimings(QObject* root, Accessor<P> profile) {
  for (const auto& timing : timings<P>()) {
    TimingEdit* edit = timingEdit(root, timing);
    auto        showTicks = [=] { edit->setTicks(ticksOf(profile(), timing.time)); };

    QObject::connect(edit, &TimingEdit::timeChanged, root, [=](int value) {
      (profile().*timing.time.set)(value);
      showTicks();
    });
    QObject::connect(edit, &TimingEdit::ticksChanged, root, [=](int value) {
      // Nothing to do if the entered count is what the profile already holds.
      if (value == ticksOf(profile(), timing.time)) {
        return;
      }
      // The box is disabled without a cycle time; never turn ticks into 0 ps.
      if (profile().getMinCycleTime() == 0) {
        showTicks();
        return;
      }
      setTicksOf(profile(), timing.time, static_cast<unsigned short>(value));
      // tRFC is stored in whole ns, so the result can round up a tick, even
      // past the box's maximum; then use the largest count that still fits.
      while (ticksOf(profile(), timing.time) > edit->ticksMaximum() && (profile().*timing.time.get)() > 0) {
        (profile().*timing.time.set)((profile().*timing.time.get)() - 1);
      }
      edit->setTime((profile().*timing.time.get)());
      showTicks();
    });
    auto restore = [=] {
      edit->setTime((profile().*timing.time.get)());
      showTicks();
    };
    QObject::connect(edit, &TimingEdit::timeEditingFinished, root, restore);
    QObject::connect(edit, &TimingEdit::ticksEditingFinished, root, restore);

    if (timing.getLowerLimit != nullptr) {
      QObject::connect(edit, &TimingEdit::lowerLimitChanged, root, [=](int value) { (profile().*timing.setLowerLimit)(value); });
      QObject::connect(edit, &TimingEdit::lowerLimitEditingFinished, root, [=] { edit->setLowerLimit((profile().*timing.getLowerLimit)()); });
    }
  }
}

template <class P>
void reloadTimings(QObject* root, P& profile) {
  for (const auto& timing : timings<P>()) {
    TimingEdit* edit = timingEdit(root, timing);
    edit->setTime((profile.*timing.time.get)());
    if (timing.getLowerLimit != nullptr) {
      edit->setLowerLimit((profile.*timing.getLowerLimit)());
    }
  }
  reloadTicks(root, profile);
}

template <class P>
void showFrequency(QObject* root, P& profile) {
  findWidget<QLabel>(root, "lFrequencyValue")->setText(QString::number(profile.getFrequency()) + " MHz");
  findWidget<QLabel>(root, "lMTValue")->setText(QString::number(profile.getMT()) + " MT/s");
}

// Fields every XMP and EXPO profile has: cycle time, voltages and timings.
template <class P>
void connectProfile(QObject* root, Accessor<P> profile) {
  auto* cycleTime = findWidget<QSpinBox>(root, "spinMinCycleTime");
  QObject::connect(cycleTime, &QSpinBox::valueChanged, root, [=](int value) {
    profile().setMinCycleTime(value);
    showFrequency(root, profile());
    reloadTicks(root, profile());
  });
  QObject::connect(cycleTime, &QSpinBox::editingFinished, root, [=] {
    cycleTime->setValue(profile().getMinCycleTime());
    showFrequency(root, profile());
  });

  connectVoltages(root, profile);
  connectTimings(root, profile);
}

template <class P>
void reloadProfile(QObject* root, P& profile) {
  findWidget<QSpinBox>(root, "spinMinCycleTime")->setValue(profile.getMinCycleTime());
  showFrequency(root, profile);
  reloadVoltages(root, profile);
  reloadTimings(root, profile);
}

}  // namespace profiletab

#endif  // PROFILETAB_H
