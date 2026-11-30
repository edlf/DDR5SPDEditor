#ifndef REGISTEREDANNEXGROUP_H
#define REGISTEREDANNEXGROUP_H

#include <QGroupBox>
#include <utility>
#include <vector>

#include "formhelpers.h"
#include "registeredannex.h"

class QCheckBox;
class QComboBox;
class QGridLayout;

// Edits the registering clock driver and data buffer control words of RDIMM,
// LRDIMM (JESD400-5D Annex A.3, bytes 248-256) and MRDIMM (Annex A.4, bytes
// 248-257) modules. Disabled for other module types, and the fields of one of
// those types are disabled for the others.
class RegisteredAnnexGroup : public QGroupBox {
  Q_OBJECT

 public:
  explicit RegisteredAnnexGroup(QWidget* parent = nullptr);

  void setSPDSource(formhelpers::SPDSource);
  // Shows the SPD's settings without writing anything back.
  void reload();

 private:
  void addClockOutputs(QGridLayout*);
  void addOutputEnables(QGridLayout*);
  void addDriveStrengths(QGridLayout*);
  void addSlewRates(QGridLayout*);
  void addDQSRttPark(QGridLayout*);
  void addMultiplexedRankFields(QGridLayout*);
  void addNote(QGridLayout*);
  void showControlWords(const RCDControlWords&);
  void showMultiplexedRankFields(const MultiplexedRankAnnex&);
  void showNotApplicable();
  // The open SPD when it is an RDIMM, LRDIMM or MRDIMM (or only an MRDIMM),
  // else nullptr.
  DDR5SPD* editableSPD() const;
  DDR5SPD* multiplexedRankSPD() const;

  std::vector<std::pair<RCDClockOutput, QCheckBox*>> clockOutputs;
  std::vector<std::pair<RCDOutput, QCheckBox*>>      outputEnables;
  std::vector<std::pair<RCDDriver, QComboBox*>>      driveStrengths;
  std::vector<std::pair<RCDSlewOutput, QComboBox*>>  slewRates;
  QComboBox*                                         dqsRttPark;
  QCheckBox*                                         dcs1Input;
  QComboBox*                                         chipSelect1Output;
  QComboBox*                                         dutyCycleAdjuster;
  QComboBox*                                         receiverType;
  formhelpers::SPDSource                             spd;
};

#endif  // REGISTEREDANNEXGROUP_H
