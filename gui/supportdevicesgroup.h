#ifndef SUPPORTDEVICESGROUP_H
#define SUPPORTDEVICESGROUP_H

#include <QGroupBox>
#include <array>
#include <functional>

#include "formhelpers.h"

class QCheckBox;
class QComboBox;
class QGridLayout;
class QLabel;
class QLineEdit;

// Edits the support devices: SPD hub, PMICs and thermal sensors (bytes
// 194-213) and the devices of the module's annex (bytes 240-247), each with its
// installed bit, type code, revision and JEP106 manufacturer ID.
class SupportDevicesGroup : public QGroupBox {
  Q_OBJECT

 public:
  explicit SupportDevicesGroup(QWidget* parent = nullptr);

  void setSPDSource(formhelpers::SPDSource);
  // Shows the SPD's devices without writing anything back.
  void reload();

 private:
  struct DeviceRow {
    QLabel*    name;
    QCheckBox* installed;
    QCheckBox* secondInstalled;  // thermal sensors only (TS1), else nullptr
    QComboBox* type;
    QLineEdit* revision;
    QLineEdit* manufacturer;
  };

  // How a row reads and writes its device in the open SPD.
  struct DeviceAccess {
    std::function<DeviceInfo(const DDR5SPD&)>        read;
    std::function<void(DDR5SPD&, const DeviceInfo&)> write;
  };

  DeviceRow addRow(QGridLayout*, const QString& name, const bool twoInstalledBits);
  void      connectRow(const DeviceRow&, const DeviceAccess&);
  void      edit(const DeviceAccess&, const std::function<void(DeviceInfo&)>& change);
  void      showRow(const DeviceRow&, const DeviceInfo&);
  void      showModuleDevices(const DDR5SPD&);

  std::array<DeviceRow, 5> supportRows;
  std::array<DeviceRow, 2> moduleRows;
  formhelpers::SPDSource   spd;
};

#endif  // SUPPORTDEVICESGROUP_H
