#ifndef PROFILETAB_H
#define PROFILETAB_H

// Shared wiring for the per-profile editor tabs.
//
// The JEDEC, XMP and EXPO tabs in mainwindow.ui reuse the same widget names,
// with a per-tab suffix (e.g. "sbtAA_XMP1", "sbtAA_EXPO2"). Instead of one
// hand-written slot per widget per tab, these helpers look the widgets up by
// name and connect them to the matching getter/setter of the profile class.

#include <QCheckBox>
#include <QLabel>
#include <QSpinBox>
#include <QString>
#include <functional>
#include <vector>

#include "ddr5spd.h"
#include "expo.h"
#include "xmp3.h"

namespace profiletab {

// Supported CAS latencies, one checkbox each (cbCL20, cbCL22, ... cbCL98).
constexpr int minCL = 20;
constexpr int maxCL = 98;

// "sbVDD" + "XMP1" -> "sbVDD_XMP1". The JEDEC tab has no suffix.
inline QString widgetName(const QString &stem, const QString &suffix) {
  return suffix.isEmpty() ? stem : stem + '_' + suffix;
}

// A missing widget means the .ui file and this code disagree on a name; fail
// loudly at startup rather than crash later on a null pointer.
template <class W>
W *findWidget(QObject *root, const QString &stem, const QString &suffix) {
  const QString name = widgetName(stem, suffix);
  W *widget = root->findChild<W *>(name);
  if (widget == nullptr) {
    qFatal("Widget not found: %s", qPrintable(name));
  }
  return widget;
}

// Profile getter/setter pair for one voltage spin box.
template <class P>
struct Voltage {
  const char *widget;
  const unsigned short (P::*get)();
  void (P::*set)(const unsigned short);
};

// Profile accessors for one timing. Widgets are sb<name>, l<name>_Ticks and,
// when the profile stores a lower limit in clocks, sb<name>_LCLK.
template <class P>
struct Timing {
  const char *name;
  const unsigned short (P::*get)();
  void (P::*set)(const unsigned short);
  const unsigned short (P::*tick)();
  const unsigned short (P::*getLowerLimit)() = nullptr;
  void (P::*setLowerLimit)(const unsigned short) = nullptr;
};

template <class P>
const std::vector<Voltage<P>> &voltages();

template <class P>
const std::vector<Timing<P>> &timings();

#define PROFILETAB_TIMING(t) {#t, &P::get##t, &P::set##t, &P::get##t##_tick}
#define PROFILETAB_TIMING_LCLK(t) {#t, &P::get##t, &P::set##t, &P::get##t##_tick, &P::get##t##_lowerLimit, &P::set##t##_lowerLimit}

template <>
inline const std::vector<Voltage<XMP3_Profile>> &voltages<XMP3_Profile>() {
  using P = XMP3_Profile;
  static const std::vector<Voltage<P>> list = {
      {"sbVDD", &P::getVDD, &P::setVDD},
      {"sbVDDQ", &P::getVDDQ, &P::setVDDQ},
      {"sbVPP", &P::getVPP, &P::setVPP},
      {"sbVmemctrl", &P::getVMEMCtrl, &P::setVMEMCtrl},
  };
  return list;
}

template <>
inline const std::vector<Voltage<EXPO_Profile>> &voltages<EXPO_Profile>() {
  using P = EXPO_Profile;
  static const std::vector<Voltage<P>> list = {
      {"sbVDD", &P::getVDD, &P::setVDD},
      {"sbVDDQ", &P::getVDDQ, &P::setVDDQ},
      {"sbVPP", &P::getVPP, &P::setVPP},
  };
  return list;
}

template <>
inline const std::vector<Voltage<DDR5SPD>> &voltages<DDR5SPD>() {
  using P = DDR5SPD;
  static const std::vector<Voltage<P>> list = {
      {"sbVDD", &P::getVDD, &P::setVDD},
      {"sbVDDQ", &P::getVDDQ, &P::setVDDQ},
      {"sbVPP", &P::getVPP, &P::setVPP},
  };
  return list;
}

template <>
inline const std::vector<Timing<XMP3_Profile>> &timings<XMP3_Profile>() {
  using P = XMP3_Profile;
  static const std::vector<Timing<P>> list = {
      PROFILETAB_TIMING(tAA),
      PROFILETAB_TIMING(tRCD),
      PROFILETAB_TIMING(tRP),
      PROFILETAB_TIMING(tRAS),
      PROFILETAB_TIMING(tRC),
      PROFILETAB_TIMING(tWR),
      PROFILETAB_TIMING(tRFC1),
      PROFILETAB_TIMING(tRFC2),
      PROFILETAB_TIMING(tRFC),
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
inline const std::vector<Timing<EXPO_Profile>> &timings<EXPO_Profile>() {
  using P = EXPO_Profile;
  static const std::vector<Timing<P>> list = {
      PROFILETAB_TIMING(tAA),
      PROFILETAB_TIMING(tRCD),
      PROFILETAB_TIMING(tRP),
      PROFILETAB_TIMING(tRAS),
      PROFILETAB_TIMING(tRC),
      PROFILETAB_TIMING(tWR),
      PROFILETAB_TIMING(tRFC1),
      PROFILETAB_TIMING(tRFC2),
      PROFILETAB_TIMING(tRFC),
      PROFILETAB_TIMING(tRRD_L),
      PROFILETAB_TIMING(tCCD_L),
      PROFILETAB_TIMING(tCCD_L_WR),
      PROFILETAB_TIMING(tCCD_L_WR2),
      PROFILETAB_TIMING(tFAW),
      PROFILETAB_TIMING(tCCD_L_WTR),
      PROFILETAB_TIMING(tCCD_S_WTR),
      PROFILETAB_TIMING(tRTP),
  };
  return list;
}

#undef PROFILETAB_TIMING
#undef PROFILETAB_TIMING_LCLK

// Profiles are reached through an accessor because MainWindow replaces its
// DDR5SPD object (and with it every profile) when a file is reloaded.
template <class P>
using Accessor = std::function<P &()>;

// Voltage spin boxes: write on change, snap back to the stored value when
// editing finishes (the setter may round).
template <class P>
void connectVoltages(QObject *root, const QString &suffix, Accessor<P> profile) {
  for (const auto &v : voltages<P>()) {
    auto *box = findWidget<QSpinBox>(root, v.widget, suffix);
    QObject::connect(box, &QSpinBox::valueChanged, root, [=](int value) { (profile().*v.set)(value); });
    QObject::connect(box, &QSpinBox::editingFinished, root, [=] { box->setValue((profile().*v.get)()); });
  }
}

template <class P>
void reloadVoltages(QObject *root, const QString &suffix, P &profile) {
  for (const auto &v : voltages<P>()) {
    findWidget<QSpinBox>(root, v.widget, suffix)->setValue((profile.*v.get)());
  }
}

template <class P>
void connectCASLatencies(QObject *root, const QString &suffix, Accessor<P> profile) {
  for (int cl = minCL; cl <= maxCL; cl += 2) {
    auto *box = findWidget<QCheckBox>(root, QString("cbCL%1").arg(cl), suffix);
    QObject::connect(box, &QCheckBox::toggled, root, [=](bool checked) { profile().setCLSupported(cl, checked); });
  }
}

template <class P>
void reloadCASLatencies(QObject *root, const QString &suffix, P &profile) {
  for (int cl = minCL; cl <= maxCL; cl += 2) {
    findWidget<QCheckBox>(root, QString("cbCL%1").arg(cl), suffix)->setChecked(profile.getCLSupported(cl));
  }
}

// Tick labels depend on both the timing and the minimum cycle time.
template <class P>
void reloadTicks(QObject *root, const QString &suffix, P &profile) {
  for (const auto &t : timings<P>()) {
    findWidget<QLabel>(root, QString("l%1_Ticks").arg(t.name), suffix)->setText(QString::number((profile.*t.tick)()));
  }
}

template <class P>
void connectTimings(QObject *root, const QString &suffix, Accessor<P> profile) {
  for (const auto &t : timings<P>()) {
    auto *value = findWidget<QSpinBox>(root, QString("sb%1").arg(t.name), suffix);
    auto *ticks = findWidget<QLabel>(root, QString("l%1_Ticks").arg(t.name), suffix);
    auto showTicks = [=] { ticks->setText(QString::number((profile().*t.tick)())); };

    QObject::connect(value, &QSpinBox::valueChanged, root, [=](int v) {
      (profile().*t.set)(v);
      showTicks();
    });
    QObject::connect(value, &QSpinBox::editingFinished, root, [=] {
      value->setValue((profile().*t.get)());
      showTicks();
    });

    if (t.getLowerLimit != nullptr) {
      auto *lowerLimit = findWidget<QSpinBox>(root, QString("sb%1_LCLK").arg(t.name), suffix);
      QObject::connect(lowerLimit, &QSpinBox::valueChanged, root, [=](int v) { (profile().*t.setLowerLimit)(v); });
      QObject::connect(lowerLimit, &QSpinBox::editingFinished, root, [=] { lowerLimit->setValue((profile().*t.getLowerLimit)()); });
    }
  }
}

template <class P>
void reloadTimings(QObject *root, const QString &suffix, P &profile) {
  for (const auto &t : timings<P>()) {
    findWidget<QSpinBox>(root, QString("sb%1").arg(t.name), suffix)->setValue((profile.*t.get)());
    if (t.getLowerLimit != nullptr) {
      findWidget<QSpinBox>(root, QString("sb%1_LCLK").arg(t.name), suffix)->setValue((profile.*t.getLowerLimit)());
    }
  }
  reloadTicks(root, suffix, profile);
}

template <class P>
void showFrequency(QObject *root, const QString &suffix, P &profile) {
  findWidget<QLabel>(root, "lFrequencyValue", suffix)->setText(QString::number(profile.getFrequency()) + " MHz");
  findWidget<QLabel>(root, "lMTValue", suffix)->setText(QString::number(profile.getMT()) + " MT/s");
}

// Fields every XMP and EXPO profile has: cycle time, voltages and timings.
template <class P>
void connectProfile(QObject *root, const QString &suffix, Accessor<P> profile) {
  auto *cycleTime = findWidget<QSpinBox>(root, "spinMinCycleTime", suffix);
  QObject::connect(cycleTime, &QSpinBox::valueChanged, root, [=](int value) {
    profile().setMinCycleTime(value);
    showFrequency(root, suffix, profile());
    reloadTicks(root, suffix, profile());
  });
  QObject::connect(cycleTime, &QSpinBox::editingFinished, root, [=] {
    cycleTime->setValue(profile().getMinCycleTime());
    showFrequency(root, suffix, profile());
  });

  connectVoltages(root, suffix, profile);
  connectTimings(root, suffix, profile);
}

template <class P>
void reloadProfile(QObject *root, const QString &suffix, P &profile) {
  findWidget<QSpinBox>(root, "spinMinCycleTime", suffix)->setValue(profile.getMinCycleTime());
  showFrequency(root, suffix, profile);
  reloadVoltages(root, suffix, profile);
  reloadTimings(root, suffix, profile);
}

}  // namespace profiletab

#endif  // PROFILETAB_H
